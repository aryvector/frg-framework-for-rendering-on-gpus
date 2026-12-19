"""Insert the coordinator's round-2 notes before '## Fixer edits' in 142 144 145 149 152-COORD.md (19 Dec 2026). Backs up first."""
import shutil, os
from frgpaths import REPORTS_DIR, SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

W = f"{REPORTS_DIR}/win"
BAK = f"{SCRATCH_DIR}/coord-142-154/backup"
os.makedirs(BAK, exist_ok=True)

NOTES = {
    142: """- Round 2 (coordinator, 19 Dec): open E R1-2: lesson.md:172 writes "its `renders/spec.txt`" for Lesson 138's
  file; build_one 142 refuses it as a missing 142 render. Name Lesson 138's file without the backticked renders/ path
  (plain words, as the page names other lessons' files). Then build_one 142, words.py 142 (must be below 11494) and
  grep the built page for bars.out (2 or more). R1-18 and R1-19 follow from R1-2: no other change.
- The writer's three replaced pictures (142-reference-b.png, 142-b05-limit-kept.png, 142b-step-19.png: this
  machine's renders, piccmp.out all 15 identical) are ACCEPTED by the coordinator (precedent 115, 122). Keep them.
""",
    144: """- Round 2 (coordinator, 19 Dec): open G11: Step 6 says Step 9's contract holds direction number 0 `1u << 31` and
  the recurrence, but the contract (lesson.md:278-280) holds neither since the G1 cut. Add ONE sentence to Step 9's
  contract with both (as Step 2 :64-66 gives them), or make Step 6's pointer name Step 2 instead. traces.py 144 and
  build_one 144 after. No other change.
""",
    145: """- Round 2 (coordinator, 19 Dec): open G N1: Step 1's heading (lesson.md:34) and the outcome (:19) say "four
  numbers"; Step 1's body (:53) now says three, Step 2 adds a fourth. Make the heading and the outcome agree with the
  body (Step 1: three numbers; the outcome may say four in all if it names Step 2's). build_one 145 after. No other
  change.
""",
    149: """- Round 2 (coordinator, 19 Dec): open E R1-1/R1-4/R1-10, one root: trace deeper_part1 (traces.cpp:72) is on no
  page block and not named byhand_*, so traces.py and blockscan.py refuse it. Rename it byhand_deeper_part1 (and
  every reference to the name), then traces.py 149 (ALL HOLD, 8 traces), blockscan.py 149, build_one 149. No other
  change.
- Test149ReservoirValidation.cpp:169-170 naming the learner's AMD run ("the learner's run; not run here"): judged
  by the coordinator, leave as is.
""",
    152: """- Round 2 (coordinator, 19 Dec): open E3: Step 9 By-hand Q3's answer (lesson.md:423-424) is wrong. Camera
  (README :77-82, std140): three mat4 = bytes 0-191, eye 192-207, frame 208, seed 212, hasHistory 216, padding 220.
  With the app's frame one uint later, at 212 (so its seed at 216, hasHistory at 220), the shader reads at 208
  whatever the app put there instead of the frame's index, its seed (212) is the app's frame index, and its
  hasHistory (216) is the app's seed (1 to 10, never 0: history used from frame 0). Rewrite the answer to say that,
  keep "checked only by reading" and the static_assert sentence. If traces.cpp holds the offsets, add a CHECK for
  208/212/216. build_one 152 after. No other change.
- The fixer's question (G3 pattern, private identifiers in Write paragraphs, in 142 143 148 150 154): judged by the
  coordinator: those pages passed their own reviews; no change.
""",
}

for n, note in NOTES.items():
    p = f"{W}/{n}-COORD.md"
    shutil.copy(p, f"{BAK}/{n}-COORD.md.pre-r2")
    t = open(p, encoding="utf-8").read()
    assert t.count("\n## Fixer edits") == 1, p
    t = t.replace("\n## Fixer edits", "\n" + note + "\n## Fixer edits")
    open(p, "w", encoding="utf-8", newline="\n").write(t)
    print("ok", p)
