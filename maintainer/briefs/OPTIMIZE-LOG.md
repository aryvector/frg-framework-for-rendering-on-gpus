# Optimizing the lesson pipeline: what was tried, what it cost, what is next

Learner's request (12 December 2026): note everything, so the pipeline can be optimized further later. Numbers are
tokens read from cache (the bulk of the usage), from `phasecost.py` over the workflow runs' transcripts
(an earlier copy of style4/cost/phasecost.py, RUN_DIR...).

## Baseline: batch 7, Lessons 61-70 (8 December, WIN5, one writer per lesson)

| phase | agents | clock | tool calls | cache read |
|---|---|---|---|---|
| write (Opus) | 10 | 606 min | 2046 | 357.6M |
| fix (Opus) | 12 | 77 min | 771 | 83.0M |
| review (Sonnet) | 8 | 70 min | 509 | 71.5M |
| run (Sonnet) | 9 | 86 min | 102 | 3.3M |
| re-check (Sonnet) | 9 | 11 min | 120 | 5.0M |
| total | | | | 520.4M, ~52M a lesson |

Main run only (wf_56fb10c1-81f); relaunches after blocks not counted, so the real cost was higher. Writer context
averaged ~175k tokens a call. Average old page (lesson.md.preD) 74k characters.

## Trial 1: Lesson 71 (9 December; app lesson, page 96k characters = 1.3x the average)

Switches: porter, sheet, gate, leanReview (workflow frg-lesson-batch.js; runs wf_78afc7f8-c91, wf_3c79ddad-8b3).

| phase | agents | clock | tool calls | cache read |
|---|---|---|---|---|
| port (Sonnet) | 1 | 5 min | 23 | 1.3M |
| write (Opus) | 1 | 22 min | 193 | 32.2M |
| gate (Sonnet) | 1 | 2 min | 11 | 0.4M |
| review (Sonnet) | 1 | 8 min | 62 | 8.2M |
| fix (Opus) | 2 | 8 min | 84 | 5.2M |
| run + re-check (Sonnet) | 2 | 3 min | 23 | 0.8M |
| total | 8 | ~50 min chain | | 48.2M (~68M expected at 1.3x the batch-7 average: about -30%) |

Result: clean after one fix round (review E2 G8 S7). Writer clock 22 min against 61 min average.

What worked: the porter's evidence folder; the gate (one fix round only); writer clock time.
What did not: the writer's context per call barely fell (175k -> 167k): the sheet saves ~65k at the start, but the
writer's own tool output fills the context again. leanReview saved nothing (8.2M against 7.1M average). The ~-45%
estimate before the trial was too optimistic.

Found and fixed during the trial (each would have cost later batches a block):
- sh2py: `NAME=${NAME:-x}` read NAME before setting it (NameError); also hit 77's SPECS. Fixed (env default).
- Runner brief: leaks target for app lessons ("kind: Shader") was read as "no target". Fixed; Lesson 62's 4 leaks
  found the same way and fixed (commit 0de85f60).
- build_one emptied the page's bottom navigation (navigation.py --write now runs under the build lock).
- childprobe.hpp still had "/proc/meminfo" and "POSIX" in comments (commit 0b9ad274).
- One block: the fixer needed two coordinator files (a spec hint, the shared header): +1 relaunch.

## Trial 2: Lesson 72 (12 December; testing lesson, page 48k characters)

Switches: porter, sheet, gate, split (leanReview dropped: it saved nothing). New since trial 1:
- split: the writer's work in two fresh Opus agents. The evidence writer ports what the porter could not, runs it,
  gives each difference its cause and writes evidence/EVIDENCE.md (every platform-bound statement -> its Windows
  value with file:line). The page writer then does steps 5, 6, 7's page.md, 8 and 9 from it. Aim: two short
  contexts instead of one long one (cost = calls x context).
- Porter does winport/README.md's standard edit for NEEDS-PORT programs (29 of the scripts left in 72-101 are
  NEEDS-PORT; most take only the standard edit), checked by cl /Zs and sh2py READY before it touches the bundle.
- build_one prints 8 lines, not ~95: the term-link list goes to work/scratch/termlinks/NN.txt.
- Pre-batch sweep (style4/presweep.py) and NN-COORD.md written before launch, as for 71.

Results (run wf_937554c3-69d, 18:20-19:25, 65 min chain, 11 agents, 404 tool calls):

| phase | agents | clock | tool calls | cache read | context a call |
|---|---|---|---|---|---|
| port (Sonnet) | 1 | 14 min | 45 | 2.75M | 61k |
| evidence (Opus) | 1 | 13 min | 69 | 7.49M | 108k |
| write (Opus) | 1 | 18 min | 113 | 22.92M | 203k |
| gate (Sonnet) | 1 | 2 min | 11 | 0.39M | |
| review (Sonnet) | 1 | 7 min | 51 | 6.04M | |
| fix (Opus) | 2 | 6 min | 75 | 4.92M | |
| run (Sonnet) | 2 | 4 min | 21 | 0.76M | |
| re-check (Sonnet) | 2 | 2 min | 19 | 0.73M | |
| total | 11 | 65 min | 404 | 46.0M | |

Result: clean after two fix rounds (review E2 G4 S6; round 2 fixed E3, E4: two claims in untouched text that the
first review missed, found by the round-1 re-check). Leaks 0, traces ALL HOLD (100 checks), blockscan ok. Page 48k
-> 28k characters.

Compared fairly (per-lesson cost from wf_56fb10c1-81f, lessons with an old page of the same size):

| lesson | old page | cache read |
|---|---|---|
| 65 | 45k | 42.5M |
| 66 | 42k | 49.6M |
| 69 | 44k | 45.9M |
| average of the three | 44k | 46.0M |
| 72 (trial 2) | 48k | 46.0M |
| big pages 62, 64, 67, 68, 70 (63 partial in that run) | 85-98k | 62.8M average |
| 71 (trial 1) | 96k | 48.2M: -23% against the big pages |

So: trial 2 saved nothing on a small page. The fixed part (porter, gate, review, a 15-minute simulate_judge run)
does not shrink with the page, and the split added a second Opus agent (7.5M) without making the page writer cheaper.

What the split taught:
- The page writer's context a call went UP (167k at 71 -> 203k): it starts by reading the brief, the sheet,
  EVIDENCE.md and the old page, then edits. Splitting the work does not shorten that start. Verdict: drop `split`.
- Where the page writer's 93 Bash calls went: 42 reads in small pieces (17 grep, 14 sed -n, 11 cat), 6 build_one,
  6 heavy.py, 3 ship_one, 3 variants.py, 2 traces, 2 diagrams, 2 shipscan, 2 linuxlines. Plus 16 Edit, 6 Write,
  9 Read. Each call re-reads the whole context, so ~40 small reads cost ~8M.
- Fixer round 1: 52 Edit calls (one per small change) for 4.9M.

Porter brief bugs found (fixed 12 Dec, backup pre-style4/win6/WIN6-PORTER.md.before-readycheck):
- `cl /Zs` had no `/I` for the SDK, so it failed (C1083 vulkan.h) as written. Now `/I "$VULKAN_SDK/Include"`.
- The brief said to run sh2py.py again to see READY, but a second run copies the bundle's lesson over SCR/sh2py and
  loses the edit, so READY could never show. New style4/readycheck.py runs sh2py's own READY check on the folder as
  it is (tested: the edited measure72.cpp READY, the Linux original NOT READY).
- winport/README.md's row for 72 nullcb.cpp now records what was done (handler dropped; the loader ends the program
  first, exit 0xC0000409). Backup pre-style4/win6/winport-README.md.before-nullcb.

Next ideas from this trial (not tried):
- Fewer, bigger reads and edits: tell the writer and fixer to read a file once in one call (whole or large ranges,
  not grep then sed then cat), and to make many small changes in one call (a patch script or one Write of a
  section). Estimate: 40 fewer calls for the writer, 40 fewer for a fixer, ~8-10M a small lesson.
- Keep `porter`, `sheet`, `gate`; drop `split` and `leanReview`.
- Expect real savings only on big pages; for small pages the next step is cutting the fixed part (a sim run of 15
  minutes in the porter is fine for tokens, but the porter's 45 calls could shrink with the readycheck fix).

## Ideas not yet tried (with the reason)

- Teach sh2py the common UNKNOWN constructs. In 71-101: 33 scripts convert, 29 NEEDS-PORT, 40 UNKNOWN; the top
  reasons: Linux words left in the output (6), layer 1.3.275 (3), grep or sed with expansions (5), g++ --version (2),
  /proc/loadavg (2), find, source, ${v/a/b}, set -o pipefail, unset, mktemp, tr. Each construct taught moves its
  scripts from the Opus writer to the Sonnet porter.
- Port ahead: run the porter over all of 72-101 in one Sonnet pass before the batches, so tool bugs (like the PART
  one) show once, not mid-batch.
- Fixers allowed to edit a spec hint (Apps/*/expected.spec) and winport/ headers, with a backup and a log line: the
  one block in trial 1 was exactly this (+1 relaunch). Not done yet: it loosens the fences; the learner decides.
- A fresh coordinator session per batch: this session is long, and every coordinator turn re-reads it. Not
  measured. The coordinator also stopped posting a line per workflow event (learner, 9 December).
- presweep.py checks only that a cited step exists, not that it still holds what is cited (Lesson 52's frame moved
  from Step 8 to Step 7 and the sweep passed 72's citation). Feeding it BATCH-PLAN.md's moved-step items would catch it.
- The writer's own checks (traces.py, build_one) run many times; a writer could run traces only for the steps it
  changed (traces.py has no per-step option yet).

## Trial 3: Lessons 73-75 (12-13 December; porter, sheet, gate, batchIO, rounds 1)

New: `batchIO` (writer and fixers told to read a file once in big ranges and make many changes in one call), one fix
round, heavy.py runs everything on a hidden desktop (style4/../hiddendesk.py), low priority as a switch (LOWPRIO).
Runs: wf_1b6dfb8f-e14 (paused for the learner's game, 2.7M lost), wf_5e30fad6-493, continuation wf_5117fc9e-c47.

| lesson | old page | new page | cache read | old-shape cost of a page this size (batch 7) |
|---|---|---|---|---|
| 75 (app) | 90k | 58k | 39.7M | 62.8M (big pages): -37% |
| 73 (engine) | 68k | 41k | 42.5M | ~55M (between the small and big averages): about -23% |
| 74 (engine) | 42k | 32k | 28.1M | 46.0M (small pages): -39% |
| total | | | 110.3M, 36.8M a lesson | batch 7: 52M a lesson |

| phase | agents | tool calls | cache read | share |
|---|---|---|---|---|
| write (Opus) | 3 | 316 | 61.8M | 56% |
| review (Sonnet) | 3 | 187 | 26.8M | 24% |
| fix (Opus, incl. 2 continuations) | 5 | 106 | 10.7M | 10% |
| port (Sonnet) | 3 | 104 | 6.5M | 6% |
| gate, run, re-check (Sonnet) | 9 | 116 | 4.5M | 4% |

What batchIO did: writer calls 105 a lesson (71: 193, 72: 113); writer cost 20.6M a lesson (71: 32.2M). Context a
call stayed ~195k: fewer calls is the whole saving. All three clean (leaks 0, traces ALL HOLD, blockscan ok).

Blocks: 73 and 75 both blocked in fix round 1 on coordinator files (answer comment, Test73Sparse.cpp descriptions,
Sparse.hpp, fixit 73a main.cpp, Apps/75a and 75b README). One Sonnet agent made the exact edits (0.1M), then a
continuation run (fixer check, runner, re-check) cleared both: +12 min clock. Third time this block has appeared
(71, 73, 75): letting fixers edit those files, with a backup and a COORD.md line, would remove it (learner decides).

Next targets: review is now 24% (8.9M a lesson, 62 calls): give it batchIO too. The writer is still 56%.

### Trial 3 with the coordinator counted (13 December)

| | batch 7 (61-70) | trial 3 (73-75) |
|---|---|---|
| agents, a lesson | 52.0M | 36.8M (+0.9M paused run) |
| coordinator during the batch, a lesson | 6.3M (62.8M / 10, end checks included) | 4.3M (12.8M / 3) |
| end checks, push, cleanup, a lesson | (in the line above) | 5.3M (26.3M / 5 lessons, 71-75) |
| total a lesson | 58.3M | 47.3M: -19% |

The coordinator (this one long session) is now 20% of the total: its context is ~300k a call (175k on 8 December),
and the end checks cost 26.3M for 87 calls. Fixed costs per batch (setup, end checks) weigh more on 5 lessons than
on 10. Cheapest next steps: a fresh coordinator session per batch; 8-10 lessons a batch; batchIO for the reviewer.

## Batch 76-80 (13-14 December; same switches as Trial 3; 76 and 79 on the AMD card)

Runs wf_861cb93b-a26, wf_00d4f215-a4c, wf_0b568231-189, wf_dfd6b2e7-908 (80 writer, stopped for the night),
wf_811a8315-fe0 (80 resumed). phasecost: 216.2M in all (cwrite 13.35M, cache 201.48M, output 1.39M).

| | 76-80 | 73-75 (Trial 3) |
|---|---|---|
| agents, a lesson | 43.2M (write 131.5M, review 45.2M, port 13.1M, fix 16.6M, rest 9.8M) | 36.8M |
| coordinator, batch + end checks, a lesson | 6.7M (33.6M / 5; 13 Dec 17:58 to the commit 14 Dec 12:09) | 9.6M |
| total a lesson | 50.0M (249.8M / 5): +6% | 47.3M |

- Writers took 61% (Opus, 406 min): 80 was split across the night pause (writer cont), 77 and 78 had big pages.
- Port took 257 min on Sonnet but only 13M: heavy.py queueing, not tokens.
- The AMD rerun hang (Git's find.exe walking C:) cost about an hour of wall time, few tokens.
- Not batch cost: the pull-collision fix on 14 December (commit 709c2a78), coordinator 45.8M (cache 45.3M,
  205 calls, 12:09 to 13:53) plus one review agent; 3 VerifyWindows runs (end11a-c) of ~27 min each.
- Wall time: 13 Dec 17:58-22:14 (4 h 16 min) + 14 Dec 09:15-12:09 (2 h 54 min) = 7 h 10 min to the batch commit;
  agents 855 agent-minutes (4 at once). Fix + push + cleanup: 12:09-13:53 (1 h 44 min).

## Sonnet writer trial: old Lesson 75 again (14 December; learner's idea)

Lesson 75's inputs restored to 0b9ad274 (before batch 71-75), rerun as wf_51f1c31f-c46 with the 13 December
switches plus writeModel sonnet, coordEdits, and the new reviewer IO rule; then 75 restored to HEAD (git clean).
Kept: work/scratch/sonnet-trial-75/ (opus/, sonnet/, blind/, opus-reports/). `phasecost.py --lesson 75` (new).

| | Opus writer (wf_5e30fad6-493 + wf_5117fc9e-c47) | Sonnet writer (wf_51f1c31f-c46) |
|---|---|---|
| write | 18.52M, 91 calls, 28 min | 20.96M, 152 calls, 24 min |
| review (Sonnet) | 11.40M, 75 calls (old rule) | 1.76M, 23 calls (reviewer IO rule) |
| fix (Opus) | 5.47M (2 agents, one coordinator block) | 9.87M |
| port, gate, run, re-check | 4.26M | 4.67M |
| total | 39.66M | 37.24M |
| review findings | E2 G10 S9 | E4 G10 S8 |
| required reading | 14628 -> 7224 (-51%) | 14628 -> 8606 (-41%) after the fix |
| end | clean | escalate: G8 (a story told twice) and G11 (new, from the fix) open |

Blind Opus judge (X = Sonnet, Y = Opus, read only): "X slightly worse"; would not ship X. Correctness Y better (X:
a wrong "the order is yours" in Step 13, an unbacked sample split); said-once Y clearly better (X tells the
a23/a24/b16/b17 story four times, page about the original's length); teaching about equal (X's traces finer, but
several X nudges and reminder boxes give the answer).

Decision: the writer stays on Opus. Sonnet used more writer tokens (more calls) and its page cost 4.4M more Opus fix
work; the cheaper Sonnet tokens do not make up for a worse page. The reviewer IO rule (14 December) is the real
saving: review -85% at the same finding count. Expected now: ~30M a lesson for agents (39.66M - 9.6M review).

Found in the shipped (Opus) page 75 by the judge, for a later fix: Step 8 tagged {quick} with By-hand questions and
no nudges, its reminder box gives part of the answer (lesson.md ~310-313 in the judge's copy:
`&VkPhysicalDeviceFeatures::shaderInt64`, `std::move(features)`); a By-hand question on vertex 7 needs the sun's
radius 34, which the page never gives (~448-449); "These three addresses" unclear (~93); RunApps stages used from
Step 6 before the pointer to Lesson 56 (~266); weak backing "(the README)" (~361) and `Index()` uint64_t (~522).

## Batch 81-90 (15 December; 6 workers, rounds 3, coordEdits, porter/sheet/gate/batchIO; lavapipe only)

Runs wf_4a8fec1e-c00 (main), wf_a726f850-4b3 (fix round 2 for 82-85), wf_bcb3ad6c-472 (port-ahead 92-100, not
batch cost: 22.2M). phasecost for the two batch runs: 343.6M (cwrite 25.17M, cache 315.82M, output 2.57M).

| | 81-90 | 76-80 |
|---|---|---|
| agents, a lesson | 34.4M (write 217.8M, fix 44.3M, review 37.5M, port 24.1M, rest 19.8M) | 43.2M |
| coordinator, batch + end checks, a lesson | 1.8M (18.2M / 10; 15 Dec 09:29 to the commit 15:09) | 6.7M |
| total a lesson | 36.2M (361.8M / 10): -28% | 50.0M |

- Writers took 63% (Opus). Per lesson 21.8M (88) to 41.1M (90).
- Review is down to 3.8M a lesson (76-80: 9.0M): the reviewer IO rule holds.
- 82-85 needed fix round 2 (one 18 min run); all 10 clean after it.
- 6 workers: heavy.py queue waits up to ~1 h (98a verify_fixits timed out once), but 10 lessons in 5 h 40 min to the
  commit against 7 h 10 min for 5. Keep 6.
- Push + cleanup 15 Dec ~19:20.

## Batch 91-101 (16 December; 6 workers, rounds 1, coordEdits, porter/sheet/gate/batchIO; lavapipe only)

Runs wf_bc5855ba-759 (main), wf_140a9017-b96 (99's writer continued after its block: test and header wording),
wf_03bf9cd3-e8d (port-ahead 103-111, not batch cost: 16.2M). phasecost for the two batch runs: 304.3M (cwrite 16.50M,
cache 285.40M, output 2.38M).

| | 91-101 | 81-90 |
|---|---|---|
| agents, a lesson | 27.7M (write 201.9M, fix 40.4M, review 40.8M, re-check 8.6M, gate 5.1M, run 4.9M, port 2.6M) | 34.4M |
| coordinator, batch + end checks, a lesson | 1.5M (16.3M / 11; 16 Dec from the start to the commit) | 1.8M |
| total a lesson | 29.1M (320.6M / 11): -20% | 36.2M |

- Writers took 66% (Opus). Port mostly paid ahead (92-100 in the last batch).
- One fix round for all; 93, 97 and 101 escalated a minor G each, judged by the coordinator (no round 2).
- Wall: workflow 3 h 23 min for 11 lessons; 101's mutations.py rerun (old test text named the AMD card) ran 1 h 35 min
  beside the end checks. Commit ~14:20, push + cleanup right after.
- presweep.py takes every lesson number, not a range: "91 101" swept only those two.

## Batch 102-111 (17 December; 6 workers, rounds 1, coordEdits, porter/sheet/gate/batchIO; lavapipe only)

Runs wf_2ec68abc-5d1 (main), wf_8256dfc8-ba3 (109's writer continued after its block: the 1.3.275 rule dropped),
wf_6ddb883e-bf4 (round 2 for 102, 103, 108, 111), wf_7baa7720-f7a (port-ahead 113-121, not batch cost: 22.6M).
phasecost for the three batch runs: 308.7M (cwrite 14.15M, cache 292.16M, output 2.39M).

| | 102-111 | 91-101 |
|---|---|---|
| agents, a lesson | 30.9M (write 211.5M, fix 44.1M, review 30.9M, re-check 7.3M, gate 5.9M, run 6.4M, port 2.7M) | 27.7M |
| coordinator, batch + end checks, a lesson | 2.1M (21.0M / 10; 17 Dec from the start to the commit) | 1.5M |
| total a lesson | 33.0M (329.7M / 10): +13% | 29.1M |

- Writers took 69% (Opus); bigger app pages (107: 128 kB, 102: 98 kB) than 91-101.
- A round 2 (four lessons, 8 min, ~11M) instead of coordinator judgment: 108's open items were real build errors in
  its traces, 111's a word count.
- Coordinator cost up: the 109 block, round 2, and end-check items done by hand (piccmp of 39 pictures, allow-list
  lines, site regeneration, a link count fixed after the final check).
- Wall: main workflow 2 h 16 min for 10 lessons; commit 12:40.
- Stray: a fixer's bite copy at the bundle root (reference/107bite) nearly went into the commit: the git step does not
  flag new top-level folders in reference/. Worth a check in endcheck's git step.

## Batch 112-121 (17 December; 6 workers, rounds 1, coordEdits, porter/sheet/gate/batchIO; lavapipe only)

Runs wf_728419cc-020 (main), wf_fce2f025-c57 (round 2 for 112, 114, 117, 119), wf_83168c96-a35 (port-ahead 122-131,
122 included on the learner's word; not batch cost: 27.7M). phasecost for the two batch runs: 329.6M (cwrite 18.86M,
cache 308.31M, output 2.47M).

| | 112-121 | 102-111 |
|---|---|---|
| agents, a lesson | 33.0M (write 219.3M, fix 45.4M, review 41.3M, re-check 9.3M, run 6.7M, gate 3.8M, port 3.9M) | 30.9M |
| coordinator, batch + end checks, a lesson | 2.0M (19.7M / 10; 17 Dec from the start to the push) | 2.1M |
| total a lesson | 35.0M (349.3M / 10): +6% | 33.0M |

- Writers took 67% (Opus); six app pages of 90-139 kB (115: 139 kB). Most per lesson: 112 (38.8M, round 2 for words).
- Round 2 (four lessons, 6 min, ~9M): word count (112), a trace name (114), one sentence (117), a contract order (119).
- Port-ahead with BB+1 included worked: 122's 8 changed bundle files set aside (hold-122) for the end checks, page 122
  rebuilt identical, files copied back after the commit. Cheap; keep it if the learner wants it.
- End-check slips by the coordinator: `--steps item1,scan,...` without snap (scan needs a snapshot: rerun), and the link
  count written before the final check (13904 -> 13905, docs rebuilt). 118's kept mutation outputs quoted a test text
  a fixer changed: rerun of 3 mutations (~6 min) by the coordinator.
- Wall: main workflow 3 h 01 min for 10 lessons; commit 16:37, push on the learner's word.

## Batch 122-131 (18 December; 6 workers, rounds 1, coordEdits, porter/sheet/gate/batchIO; lavapipe only; all ported ahead)

Runs wf_b1917c14-39e (main), wf_f145bf07-8bc (round 2 for 123, 126, 128), wf_be86f08d-af4 (round 2 for 129: an
accepted test check), wf_068964a5-601 (port-ahead 132-141, 132 included; not batch cost: 27.4M). phasecost for the
three batch runs: 293.5M (cwrite 16.10M, cache 274.92M, output 2.51M).

| | 122-131 | 112-121 |
|---|---|---|
| agents, a lesson | 29.4M (write 193.3M, fix 42.0M, review 37.3M, re-check 11.1M, run 5.7M, gate 4.1M) | 33.0M |
| coordinator, batch + end checks, a lesson | 2.6M (25.7M / 10; 18 Dec from the start to the push) | 2.0M |
| total a lesson | 31.9M (319.2M / 10): -9% | 35.0M |

- All ten ported ahead, so no porter in the batch; writers 66% (Opus). Most per lesson: 126 (38.2M, round 2 for words).
- Wall: main workflow 2 h 25 min; round 2 12 min; 129's round 7 min; end checks ~1 h 20 min (one verify stopped and
  rerun after 129's test change: start verify only after every writer's "For the coordinator" item is judged).
- End-check finds: page 132 had been built with its porter's outputs (git step "differ: lessons/132-..."): copied
  from the snapshot (runbook section 2 now says so). 5 old pictures (122 x4, 127a-step-14) replaced by renders made
  here; 131's a16/a24/a25 had no kept render: rendered with KEEP=, identical. Earlier STATUS files said reference apps
  "105 of 107"; the report lists 102 (100 of 102).
- Port-ahead brief bug: the cl /Zs line lacked /I frg/include (C1083 for 133-140); fixed in WIN6-PORTER.md.

## Batch 132-141 (18 December; 6 workers, rounds 1, coordEdits, porter/sheet/gate/batchIO; lavapipe only; all ported ahead)

Runs wf_04af4fd1-600 (main), wf_505666c5-a21 (round 2 for 132, 134, 135, 137, 139, 140), wf_f4410486-18b (port-ahead
142-151, 142 included; not batch cost: 24.7M). phasecost for the two batch runs: 293.6M (cwrite 13.64M, cache
277.50M, output 2.49M).

| | 132-141 | 122-131 |
|---|---|---|
| agents, a lesson | 29.4M (write 194.9M, fix 45.3M, review 33.0M, re-check 9.1M, run 6.8M, gate 4.5M) | 29.4M |
| coordinator, batch + end checks, a lesson | 2.6M (26.2M / 10; 18 Dec 12:50 to 17:10) | 2.6M |
| total a lesson | 32.0M (319.8M / 10): +0% | 31.9M |

- Wall: main workflow 1 h 55 min (fastest of the 10-lesson batches); round 2 15 min; end checks ~1 h 30 min.
- Six round-2 lessons, each one small item (words, a number, a wrap): rounds 1 leaves about half the lessons with one
  item; round 2 is cheap (1.3M of agents a lesson).
- End-check finds: page 147 tripped check_api_names (Blocked) once 132 stopped shipping renders/132/shaders (a page's
  own function found only in another lesson's shipped shader): api_names_allow.txt. The verify report's "105 of 107
  reference apps passing" counts 5 TestEngine/exerciser checks too; the report lists 102 apps (100 pass): the
  coordinator wrongly "fixed" STATUS to 105 of 107 and undid it after the push (eb870634); the tag message keeps it.

## Batch 142-154 (19 December; the last batch, 13 lessons; 6 workers, rounds 1, coordEdits, porter/sheet/gate/batchIO; lavapipe only; 142-151 ported ahead, 152-154 porters inline)

Runs wf_050dff3e-1cd (main; launched on Fable by mistake, stopped, resumed on Opus with Fable's finished work kept:
writers 142 143 148 150 153 and parts of fixes on Fable), wf_2fff9e12-463 (round 2 for 142, 144, 145, 149, 152).
phasecost for both: 369.7M (cwrite 17.43M, cache 348.10M, output 4.14M); the three inline porters (7.9M) included.

| | 142-154 | 132-141 |
|---|---|---|
| agents, a lesson | 28.4M (write 230.8M, fix 66.7M, review 40.2M, re-check 10.2M, run 8.4M, port 7.9M, gate 5.6M) | 29.4M |
| coordinator, batch + end checks, a lesson | 1.6M (21.4M / 13; 19 Dec) | 2.6M |
| total a lesson | 30.1M (391.1M / 13): -6% | 32.0M |

- Wall: main ~74 min after the resume (plus the Fable part before it); round 2 3 min; end checks ~1 h 20 min.
- Not comparable cleanly: part of the writing ran on Fable, not Opus (learner: never again, frg-no-fable memory).
- End-check finds: page 150 `Le` and Apps/154b README `ShadingPoint` tripped check_api_names (ShadingPoint was found
  before only in 148/149 shipped shaders, now .noship): api_names_allow.txt. 147 make.out reshipped (the writer
  reran make.py after ship). tools/__pycache__ from running check_pages.py without env.sh. verify: 1 line differs,
  the Windows build (Windows Update).

## Brief D, plain-language pass (20 December; 151 lessons after the pilot of 26, 102, 140; 6 workers; prose only)

Runs (maintainer/pipeline/frg-plain-batch.js: editor Opus, checker and runner Sonnet, a second round when the checker
finds something). phasecost TOTAL (input + cwrite + cache + output):

| batch | lessons | run | tokens | a lesson | wall | clean after round 2 |
|---|---|---|---|---|---|---|
| A | 01-25, 27 | wf_42e3c6e8-9da | 53.7M | 2.1M | 28 min | not recorded; the coordinator restored trace quotes |
| B | 28-53 | wf_93733f30-934 | 68.9M | 2.7M | 29 min | 19 of 26 |
| C | 54-79 | wf_ded9c60b-7b8 | 71.6M | 2.8M | 30 min | 23 of 26 |
| D | 80-101, 103, 104 | wf_84ada036-421 | 73.4M | 3.1M | 29 min | 22 of 24 |
| E | 105-129 | wf_1220bc58-cbc | 90.2M | 3.6M | 35 min | 19 of 25 |
| F | 130-139, 141-154 | wf_fa66e89f-080 | 128.1M | 5.3M | 44 min | 15 of 24 |
| all | 151 | | 485.9M | 3.2M | | |

- Not in the table: the pilot (about 1.1M of agents for 3 lessons, by the workflow's own count), the round-3 Opus fixers
  (55 and 65 in C; 130, 131, 135, 137, 147, 154 in F, about 75k each by their own count) and the coordinator.
- The cost grows with the page: F's pages are the longest, and at their required-reading cap every restored word
  must be paid for by a cut, which takes a third round.
- What the checker caught most: a pronoun ("It", "These", "its") left pointing at the wrong noun after a split, a
  dropped qualifier ("where it needs them", "all", "again", "afterwards"), and a colon turned into a full stop that
  lost its "because".
- Candidates (longsent.py: over 35 words, stacked possessives, two colons) over all 154 pages: 4540 before, 218 after.
