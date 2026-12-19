# Brief: the independent review of one lesson of 41-101 (WIN5, 6 December 2026)

You did not write this page. Find what is wrong before the learner does. You change no file except your report: you
report, with evidence, and the writer fixes. For Lessons 41-101 this brief replaces REVIEW-BRIEF.md, WIN-REVIEW.md,
WIN4-REVIEW.md and SHADER-REVIEW-ADDENDUM.md.

Read maintainer/RULES.md, then maintainer/briefs/WIN5-BRIEF.md: what the writer was asked to do,
this machine, how to run things here, and the rules under "The text", which are your checklist. The writer's report is
work/reports/win/NN-WRITER.md. The old state: SCR/lesson.md.linux and SCR/old.html (SCR =
work/scratch/style4w-NN), work/backups/renders-linux/NN/ and fixits-linux/NNa/.
Every Bash call starts with `source maintainer/env.sh`. Scratch only in
work/scratch/review-w-NN/. Python only through the Write tool: never a heredoc, never `python3 -`.
Lessons 76 and 79 only (learner, 13 December 2026): every GPU run sources `maintainer/env-amd.sh` in place of env.sh (the AMD RX 9070 XT as the only device; lavapipe lacks sparse binding and external memory). Every other lesson: env.sh, lavapipe. See NN-COORD.md.

## Who reviews what

Engine and testing lessons: one reviewer per lesson. The 22 lessons marked `kind: Shader` (shader lessons 43, 44, 46
and the 19 app lessons) go to TWO shared shader reviewers; each keeps its own lessons for their re-checks. One report
per lesson.

## What to check

The page is new text: every line of lesson.md, renders/traces.cpp, variants.py, diagrams.py and fixit NNa's page.md is
in scope, and the built page as the learner sees it (lessons/NN-*.html in the course).

1. **Numbers and outputs.** Every number, count, size, output line, compiler word and verdict ("caught by ...",
   "checked only by reading") is in a Windows run file: renders/*.out, sim/*.txt, mutations.out,
   fixits/NNa/broken.txt. Quote the run line for each you checked. Anything that presents a Linux run as this
   machine's is an E finding.
2. **Windows only (W8).** No Linux text, no `(Linux: ...)`, no Linux/Windows comparison, no layer-1.3.275 comparison,
   no comparison of cl with Clang or g++. Compiler words are cl's with the C-number and "MSVC 19.51" nearby. Start from
   the writer's SCR/prescan.out and their verdicts, then run
   `python3 maintainer/tools/linuxlines.py --out work/scratch/review-w-NN/ll --sizes
   work/scratch/review-w-NN/ll/sizes.tsv NN` (both options always) and judge each hit. Grep yourself the words
   neither covers: "measured", "here", "this machine", "not checked", "not made here", and diagrams.py, turn/,
   shaders/ and the course's Apps/NNa and NNb. The built page must not contain "1.3.275" (lesson.py's LAYER_NOTE).
3. **The fourth shape.** Check maintainer/RULES.md's eight rules on every step and report each breach: said once; idea steps
   open the box (what it is for, where it sits, one unit by numbers); one new word at a time; lean only on what was
   taught (look each term up in maintainer/briefs/TERMS.md and the lesson it names); show before telling;
   one step, one idea; never dictate the code (a build step is intro, trace, two-line contract, further cases, By hand,
   one-line requirements, When you are stuck, What you see now; list the tests in frg/tests/TestNN*.cpp and find each
   edge case on the page); true detail not needed to write the code in a closed Deeper box. Then WIN5-BRIEF's list
   under "The fourth shape". Shader lessons: rules 1, 3, 4 and 8 only; no contract, no rule 7, no leak target, no
   halving target, but nothing said twice. An app lesson's shader parts: from 83 on, the
   writer's list "concept: Work it out" / "plumbing: fourth shape" (WIN5-BRIEF.md step 5, learner 14 December):
   a G finding for a step on the wrong side (a concept shader given line by line, or plumbing turned into questions),
   and an E for a @question whose number the trace or a run does not give. Before 83: fourth shape.
4. **Other lessons and names.** Every claim about another lesson (number, step, what it teaches) checked in that
   lesson's lesson.md as it is now. Every function, type, file path or module named exists in the course's frg/include
   (or tools/api_names_allow.txt says why not).
5. **VUIDs and the layer.** `python3 maintainer/tools/vuidcheck.py NN`: each VUID against SDK 1.4.357's registry
   and installed layer (it does not find short forms such as `pCode-08740`: grep those). A specification quote matches
   the 1.4.357 text or names its version. Each layer claim names the messenger and matches its run (WIN5-BRIEF, "The
   validation layer 1.4.357"); a test description or header comment that contradicts the runs is a finding with
   file:line.
6. **Traces.** Do not rerun traces.py. Read the writer's last traces output and check it is newer than every changed
   file of the lesson and ends ALL HOLD (the end checks rerun traces for every lesson). Read traces.cpp: each CHECK
   tests all of what its comment claims; every By-hand answer, further case and Deeper number is backed by a check, a
   WRONG or a COMPILES entry; every page code block is a trace or in NOT_CODE with a reason you agree with. A claim with
   no check is a finding. The writer's SCR/bite.out shows each CHECK bites.
7. **Scripts and what ships.** Each converted script measures what its .out and the page say, on this machine.
   lessons/renders/NN in the course holds no .sh, no answer (only mutations.py and app variants/*.patch may hold answer
   lines), no traces.cpp, variants.py or traces.out; a shipped script names no maintainer path, maintainer/tools or heavy.py,
   and says "not in your copy" within its first 8 lines when it needs files the learner lacks. Judge
   `python3 maintainer/tools/style4/shipscan.py NN`.
8. **Pictures.** A claim that pictures are identical or differ is backed by piccmp.py output
   (`python3 maintainer/tools/piccmp.py A B`), never by ImageChops getbbox (alpha only on RGBA).
9. **Build.** `python3 maintainer/tools/build_one.py NN`: report its output. blockscan ok; leaks as WIN5-BRIEF
   says. Open the HTML: a bare <word> in prose vanishes; a wrapped line starting "NNNNN." becomes a list item.
10. **Required reading.** `python3 maintainer/tools/style4/words.py work/scratch/style4w-NN/old.html <new
    page>`: about half for engine, testing and app lessons; if not, find what is said twice.
11. **Shader lessons (43, 44, 46).** Every @question's number against a run or a derivation you redo; every @practice
    spec against the answer shader (re-render with shadertool from your scratch folder, on a course copy, never the
    live course); turn/variants.py and its .out: each mistake the page names is measured and fails as the page says.
12. **App lessons.** Read Apps/NNa and NNb (README.md, expected.spec) and renders/appvariants.out: each check fails for
    the variant aimed at it, and the page names the mistakes no check catches. Do not run apps. For window renders,
    sampleRateShading and the fork/waitpid programs, see WIN5-BRIEF's "DECIDED BY THE LEARNER": a window run quoted
    without its Windows output (or a `--headless_surface` run shown as run here), a `signal NN` line where the port
    prints an exception code, or a "never ran the probe" line presented as a result, is an E finding.
13. **Machine-sounding prose (learner, 6 December).** Run the skill `no-ai-slop` in detection mode only, on the
    prose of lesson.md (not code, outputs or quotes): it must not rewrite anything. Judge each hit against the rules
    under "The text" and maintainer/RULES.md's eight rules; those win where they disagree. A hit that hides or blurs a fact is a
    G finding; any other real hit is an S. No E finding for style alone. Skip this item if the skill is not available
    to you, and say so in the report.

Patterns earlier reviews found; look for each: the same fact said two to six times (most common finding of 30-40); a
"measured" table that the reference implementation of the learner's own step printed; a figure naming a different
VUID, number or step than the text; a claim that FRG calls a function no framework code calls (grep
reference/engine_reference/refimpl.cpp); precision and rounding (RTE only when declared); a quoted count of exactly
10 layer reports (capped); a handle value from a layer message (may differ per run: rerun before judging); a message
that is lavapipe's, not the layer's; `--strict` described as checking pictures; a number not said to be shadertool's or
a numpy script's; a hint that disagrees with "my code"; outputs with a bare True/False, a maintainer path or an account
name. Vulkan-Docs 1.4.367 is cited on purpose on some pages: not a typo.

## Cost (the learner asked for a full review at less cost)

No heavy job: no traces.py, resim, mutations, TestEngine, apps or converted scripts. A light check of seconds (a
grep, vuidcheck, piccmp, one shadertool render on a course copy) is allowed, in work/scratch/review-w-NN/; say in
the report what you ran.
Re-check: the coordinator resumes you (same agent) after the writer's fixes. Check only your findings and the lines
each fix touched; reply with the counts still open. In a workflow run the re-checker is a fresh agent: read your
report and the writer's "Fixes, round N" section first; the same rule applies.

## What you hand back

work/reports/win/NN-REVIEW.md: numbered findings E1.., G1.., S1.. (E wrong, G gap: true but unbacked
or missing, S suggestion), each with the place (lesson.md line or step), what is wrong, the evidence (file:line) and
the fix you propose; then what you checked and found right. There is no upper limit on findings. Reply in at most 8
lines: the counts and the worst three.
