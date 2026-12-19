# Coordinator runbook: one batch of FRG lessons, from "Start working on x-x" to a clean workspace

Written 13 December 2026 from batches 71-75 (the WIN6 pipeline). Read this whole before anything else in a new
session; it replaces rediscovering the steps. Run everything from the repo root; every Bash call starts with
`source maintainer/env.sh;`. Python only from script files (a hook blocks `python -c` and heredoc python).
T = maintainer/tools, C = the live course (course/), B = the reference folder (reference/), scratch = work/scratch,
reports = work/reports (both ignored by git).

State on 19 December 2026: all 154 lessons are done, and every renders script runs on Windows. The porting steps
(sh2py.py, port ahead, the porter) are history. A lesson reworked or added later runs with `porter` off: its renders
scripts are already .py, and the writer reruns them (WIN5-BRIEF.md step 3, without the sh2py parts).

## The learner's standing rules (from memory; they bind)

- Start a batch only on "Start working on x-x lessons", and only that range. App lessons 102-154 need no extra
  question since 14 December: their shape is decided (maintainer/RULES.md; WIN5-BRIEF.md step 5, "App lessons from 83 on").
- Batches run while the learner is at the PC; no night runs (learner, 14 December).
- Report a block, an escalation or a dead agent at once, unasked. Otherwise say nothing until the batch ends: no line
  per workflow event, no progress polling.
- Back up before every change; move to `work/scratch/trash/`, never delete (except emptying the trash at the end).
- Fix clear bugs directly (back up, fix, test, log); ask only for sensitive things.
- Pull collisions: fixed 14 December 2026 (the course's fixits and MyTests.cpp starters live in originals/, the
  learner's copies in fixit/ and testing/ are git-ignored). The git step refuses a commit that carries fixit/ or a
  testing/*/MyTests.cpp, or changes NOTEBOOK/review-log.md.
- The learner may be gaming: window runs go to a hidden desktop (heavy.py does it). If they say the PC is slow:
  `touch maintainer/tools/LOWPRIO` (below normal priority for every batch process); remove it when they say
  the game is over. "Pause" = TaskStop the workflow, then kill only the batch's own processes (command lines under
  maintainer/tools, work/scratch, style4w), with `taskkill /PID <pid> /T /F`.

## 1. Before launch (about 10 minutes, no agents)

0. `git status --short`: only hub/src-tauri/tauri.conf.json may show. Anything under course/ or reference/
   (e.g. Lesson 75 from the 14 December Sonnet-writer trial not yet restored to HEAD) = stop and tell the learner.

1. `python $T/heavy.py python $T/style4/presweep.py work/scratch/presweep-AA AA ... BB`: reruns the batch's
   fixits and the ones its pages show, old-platform words in the coordinator files, step citations. Read
   OUT/SWEEP.md. Kept fixit outputs "DIFFERS" with only the `·` -> `-` title and a new compiler line = from before
   the move: expected, the porter reruns them.
2. Per lesson: `grep -n "NN" $T/winport/README.md` (hand-edit list, known ports), `grep -n "NN" $T/style4/BATCH-PLAN.md`, the
   lesson's `kind:` and whether `Apps/NNa` exists (an app lesson, even with kind: Shader).
3. Write `work/reports/win/NN-COORD.md` for every lesson (template: maintainer/briefs/COORD-TEMPLATE.md): leaks
   target 0; the sweep's results; winport notes; for an app lesson the app shape: from 83 on
   "mixed, decided by you step by step: WIN5-BRIEF.md step 5 (learner, 14 December)", NOT 75-COORD.md's 8 December
   section; "a window run only through heavy.py".
4. Check no stale scratch: `ls -d work/scratch/style4w-NN` must not exist (move old ones to trash), except a
   lesson ported ahead (its style4w-NN/evidence/INDEX.md is the porter's work: keep it).
5. Tell the learner, in one line each: the range, and the pull-collision issue.

## 2. Launch

Workflow with scriptPath (a name registry may hold an old copy):
`Workflow({scriptPath: "<repo>/maintainer/pipeline/frg-lesson-batch.js",
args: {repo: "<repo>", lessons: [biggest page first], shader: [the kind: Shader ones, app lessons included],
sheet: true, gate: true, batchIO: true, rounds: 1, workers: 6, coordEdits: true}})`.
Six lessons run at once: pass workers: 6 (learner, 15 December; Ultra plan this month). Batch processes use 8 of the 12 logical CPUs (lowprio.py sets the affinity; 4 stay free for the learner), heavy.py has 5 slots. Log how long heavy.py queues in the first batch at 6; back to 4 if 6 is not faster. Batches of 10 (learner, 14 December): the fixed cost (setup, end checks) is
paid once per 10. The switches (14 December): batchIO now also covers reviewers and re-checkers; coordEdits lets
fixers make factual edits to coordinator files themselves (they log each under "## Fixer edits" in NN-COORD.md);
writeModel stays unset (Opus): the Lesson 75 trial found a Sonnet writer slightly worse and no cheaper (OPTIMIZE-LOG.md, "Sonnet writer trial").

Port ahead (history: learner, 14 December): right after launching a batch, launch a SECOND run of the same script for the
NEXT batch's lessons with `args: {lessons: [next batch], shader: [...], portOnly: true, workers: 2}`, ALL of them,
the lowest one BB+1 INCLUDED (learner, 17 and 18 December; replaces the old leave-out rule). endcheck's rebuild
builds page BB+1 from the bundle, so before the end checks set BB+1's porter files aside: copy every file
`git diff --name-only -- reference/lessons/BB+1 reference/fixits/BB+1a` lists to work/scratch/hold-BB+1/ (same
relative paths), `git restore` those two folders, run the end checks and commit, then copy the files back (done for
122 in batch 112-121: page 122 rebuilt identical). If the live page BB+1 was built while its porter files were in
place (batch 122-131: page 132 showed the porter's outputs; the git step said "differ: lessons/132-..."), copy the
snapshot's page over it before the final check. It runs only
the Sonnet porters (their scratch style4w-NN/evidence/ and their renders .py/.out in B/lessons/NN/renders). The next
batch then passes `ported: [every lesson that came back "ported"]`, so its writers start at once. Port-ahead survives a new chat:
check `work/reports/win/PORTAHEAD-*.md` for the range (the ported list and notes to copy into the NN-COORD.md files).
Lessons with no port ahead ran their porters inline (porter: true). Porters write only the bundle's
lessons/NN/renders, an engine lesson's lessons/NN/sim, fixits/NNa/broken.txt and fixed.txt, and scratch; the end
checks' git step must not commit them with the current batch (section 4.7).

Then one silent watcher, Bash with run_in_background (not Monitor: each Monitor expiry costs a coordinator turn):
`J=<transcript dir>/journal.jsonl; until [ -f "$J" ] && grep -q -E '"status":"(blocked|failed)"|"result":null' "$J";
do sleep 20; done; echo block`. Wait for its notification or the workflow's; do nothing in between.

Changing the workflow: back it up to work/backups/, edit, run
`node maintainer/pipeline/wftests/wftest4.mjs maintainer/pipeline/frg-lesson-batch.js` (and wftest5, wftest6):
every line must be "ok".

## 3. A lesson comes back blocked (or the watcher fires)

`python $T/style4/cost/needs.py wf_<run>` prints each blocked or dead agent, its needs and its transcript path.
- Blocked on the coordinator's files (answers in B/lessons/NN/answer and their copies in B/engine_reference and
  B/lessons/NN/sim/chunks.json; frg/tests/TestNN*.cpp descriptions; frg/include headers; fixit main.cpp comments;
  Apps/*/README.md and expected.spec; winport headers): seen in 71, 73 and 75. With coordEdits on, fixers make the
  factual ones themselves; a block left here is a non-factual one (a test's check, an answer's behaviour, a tool):
  judge it yourself. For a factual one a fixer could not do: if the edits are exact and factual,
  give them to ONE Sonnet agent (prompt: the edits old -> new, grep every copy across course/ and reference/, back up
  to work/scratch/coord-AA-BB/backup/, no builds, append "## Coordinator edits" to NN-COORD.md, return files and
  grep proofs). Check its report, then relaunch only those lessons as continuations:
  `args: {...same switches, lessons: [..], reviewed: {NN: {E, G}}, startRound: {NN: 1}, cont: {NN: <the blocked
  fixer's transcript>}}` (E and G from the review's result in the journal). Add to NN-COORD.md any check the
  continuing fixer must put in its run list (e.g. reftest.py NN after a test file changed).
- A judgment the learner owns (lesson shape, scope, dropping content): ask the learner, with the evidence.
- A dead agent (null): relaunch that lesson with cont = its transcript.

## 4. End checks (after every lesson is clean)

E = a FRESH folder each run (endcheck refuses an existing --out): work/scratch/endNN, endNNb, ...
1. `python $T/endcheck/endcheck.py --lessons AA-BB --out E --steps snap,rebuild,site`. Typical faults:
   - check_api_names "bare X — not an engine name" for a name the page shows from a renders program: add a line to
     C/tools/api_names_allow.txt (page, name, reason with file:line), as 75's Object and Out.
   - "the live course is not up to date": in the live course run `python $T/build_one.py NN` for each page listed,
     then in C: tools/make_terms.py, tools/navigation.py --write, tools/make_reviews.py, tools/make_site_index.py.
   Rerun into a new E until snap, rebuild and site are ok with "differ 0".
2. In parallel, both background, each into its own new E: `--steps snap,verify --ref-report maintainer/baseline/windows-report.txt`
   (about 27 min; after the batch, copy E/course/windows-report.txt over the baseline, with the account folder written
   `C:\Users\you` and the course folder `C:\FRG\course`) and `--steps item1,scan,pictures,docs,strays`. ONE verify a batch: start it
   only when no course code (frg/, answers, tests, Apps/ sources) will change any more; edits to pages and docs
   after it do not need a rerun. If verify dies at the report compare (wrong ref path), rerun it with
   `--verify-reuse` (minutes, not 27).
3. Read every lesson's "## Fixer edits" in NN-COORD.md (coordEdits): each must be factual, with a backup and every
   copy changed (grep the old text across C and B: 0 hits). Then judge every hit (results/*.md "LEFT"): leaks/shipscan/prescan hits against work/reports/win/NN-WRITER.md and
   NN-REVIEW.md (the variants/*.patch, generic measureNN.cpp lines and `wrong++` read as g++ are known, judged);
   pictures: each picture on the pages compared (piccmp.py, every channel) with a render made here (the writer's
   renders/piccmp.out, or the porter's appsim pictures in style4w-NN/course/lessons/images); strays to trash.
4. Docs (before the final snapshot): course docs/TODO.md and docs/NOTES.md ranges ("01 to BB", "from Lesson BB+1"),
   a new section at the top of docs/STATUS.md and of CHECKPOINT-STATUS.md (copy the last batch's, new numbers), then
   in C: tools/make_docs.py and tools/make_site_index.py. Also the repo root README.md (missed from 71 to 121, fixed
   18 Dec): `python .github/readme/make_readme_art.py BB` in the repo root, then the progress alt text (parts from
   course/assets/site-nav.js), the tag lines, "Lessons 01 to BB" twice ($T/style4/batch-scripts/readme154.py); commit
   README.md and .github/readme/progress-*.svg with the batch. Scripts with each old text asserted once, backups first
   (the last batch's: $T/style4/batch-scripts/docs154.py and docs154b.py; copy and change them).
5. STATUS-AA-BB.md in E (template: the last tag's message, `git tag -l --format='%(contents)' lessons-142-154`): what changed, checks with results,
   open items. It is the tag message.
6. `--out <new E> --steps snap,rebuild,site,git --status <STATUS file>`: must end "git: ok", differ 0.
7. `git add -A course reference`, then `git restore --staged -- reference/lessons/NN reference/fixits/NNa` for
   every next-batch lesson ported ahead (the porter rewrites renders/, an engine lesson's sim/ and the fixit's
   broken.txt and fixed.txt) (and anything else of a later lesson), then `--steps staged` (same E): ok. Then commit as the repo's user
   (Ary, the noreply address), message "Lessons AA-BB redone on Windows" (NO Co-Authored-By line: learner, 19 Dec), and
   `git tag -a lessons-AA-BB --cleanup=verbatim -F <STATUS file>`. Push main and the tag only when the learner says
   so (the push may need their approval).

## 5. After the push

1. `python $T/clear_scratch.py <E that ran verify> --keep <next batch AA-BB>` (dry run), then add `--do`: --keep
   spares the next batch's ported scratch (style4w-NN).
2. Empty `work/scratch/trash/` (the learner asked for it on 13 December; `cmd /c rd /s /q` per child).
3. `git status --short --ignored` in the repo root: nothing ignored outside work/, dot-folders, hub/src-tauri/gen,
   hub/tests/node_modules and the installer in the root; course/progress holds only README.md. Strays (.frg_check.png,
   __pycache__ under reference/) to trash, then empty it.
4. Costs: `python $T/style4/cost/phasecost.py wf_<runs>` (and `--by-lesson`), `python $T/style4/cost/coordcost.py
   <start> <end>` for this session's own share; add a section to maintainer/briefs/OPTIMIZE-LOG.md. The cost scripts read the
   session transcripts from the folder in `FRG_TRANSCRIPTS` (maintainer/README.md, "Costs").
5. Update "Where things stand" in maintainer/README.md: batch done, commit, tag, pushed.
6. Tell the learner: result, cost a lesson against the last batch, what is open. Raise pull collisions.

## Costs to expect (OPTIMIZE-LOG.md)

Last batch (76-80, 5 lessons): 50.0M a lesson in all (agents 43.2M: writer 61%, review 21%; coordinator 6.7M),
7 h 10 min wall. Aim with the 14 December switches (the reviewer IO rule cut review by 85% in the Lesson 75 trial) and batches of 10: about 35M a lesson; measure and log it. A coordinator call costs its whole context: keep turns few, read files in big pieces, delegate collation
to Sonnet. A fresh session per batch keeps the context small.
