"""Batch 142-154 (19 Dec), the last batch: write the STATUS file (with LINKS and VERIFY filled in); new sections in
docs/STATUS.md and CHECKPOINT-STATUS.md.
Usage: docs154b.py LINKS VERIFY_FILE  (LINKS = link and anchor count of the final end check; VERIFY_FILE = the verify
lines, written by the coordinator from the verify step's report). Refuses to overwrite the STATUS file."""
import shutil
import sys
from pathlib import Path
from frgpaths import REPO_DIR, SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
C = Path(REPO_DIR + '/course')
BK = Path(f'{REPO_DIR}/work/backups/win7/docs-before-154'); BK.mkdir(parents=True, exist_ok=True)
ST = Path(f'{SCRATCH_DIR}/status-142-154/STATUS-142-154.md')
LINKS = int(sys.argv[1])
VERIFY = Path(sys.argv[2]).read_text(encoding='utf-8').rstrip('\n')
assert not ST.exists(), ST
ST.parent.mkdir(parents=True, exist_ok=True)


STATUS_FILE = f"""# FRG course: Lessons 142 to 154 redone on Windows (19 December 2026): the whole course done

## What changed

- Lessons 142 to 154, the last thirteen, show runs made on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build
  Tools) and the Vulkan SDK 1.4.357 (validation layer 1.4.357), on Mesa 25.2.8's lavapipe,
  `llvmpipe (LLVM 21.1.7, 256 bits)`: every output measured again, every command a Windows command, their fixits
  (142a to 154a) and shipped files included. Every old shell script in their renders folders became a Python script
  and was run here, or was dropped where the page no longer used it. With them, all 154 lessons are redone.
- All thirteen are in the fourth shape. The app lessons (142, 143, 146, 147, 148, 150, 152, 153 and 154) have the
  mixed shape decided on 14 December: a shader step that holds the lesson's idea is a "Work it out" step, every other
  step the fourth shape.
- Each lesson was redone by one agent and reviewed by another that did not write it; every error and every finding
  of weight the review found was fixed and re-checked. Five lessons needed a second, small fix round (142, 144, 145,
  149 and 152).
- Lessons 144 and 145: the measuring programs, built before with `g++ -ffp-contract=off`, are built with cl
  `/fp:precise` (no contraction); their outputs are byte for byte the earlier ones.
- Lesson 147: a variant that crashes ends with exit code -1073741819, 0xC0000005 (an access violation), and the page
  says so.
- Lesson 152: the race without a barrier is measured here (two or three of six checks pass); the page and
  `Apps/152b/expected.spec` give this machine's numbers.
- Lesson 153: lavapipe has no `VK_KHR_cooperative_matrix`, so the emulated paths run here, as the page says.
- Lessons 142 to 154: the variant generators, the trace programs and the scripts that read the
  maintainer's files are no longer shipped; their outputs are.
- Course files:
  - `Apps/142b/expected.spec` and `README.md`, `Apps/148b/expected.spec`, `Apps/152a/expected.spec`,
    `Apps/152b/expected.spec`, `Apps/153b/expected.spec`: the "why" of some checks (and one README phrase) say what
    the runs here show; no check changed.
  - `tools/api_names_allow.txt`: page 150's `Le` (the README's name for the lamp's light) and `Apps/154b/README.md`'s
    `ShadingPoint()` (the app's own shader function, no longer also defined in a shipped shader of Lessons 148 and
    149).
- Pages 142 to 154, five review pages, the terms and the site search rebuilt.
- `docs/TODO.md`, `docs/NOTES.md`, `docs/STATUS.md` and `CHECKPOINT-STATUS.md`: now every lesson; the third
  edition's shapes are gone from every page. The repository's `README.md`: 154 of 154.

## Checks run (on this machine, 19 December)

- Every code block on pages 142 to 154 run (traces): 13 of 13 lessons hold every check (156, 623, 376, 57, 239, 112,
  186, 114, 214, 70, 113, 155 and 115 checks); each lesson's checks were also run against wrong versions of its code,
  and the runs are kept.
- Every page block checked against the traces (blockscan): 13 of 13 ok. Answer lines outside the held parts: 0.
- Shipped files (`lessons/renders/142` to `154`, 447 files): no old shell script, no trace program, no answer, no
  account name. Two empty `words.out` (152 and 154: nothing on the error stream) are kept on purpose. The answer-line
  scan flags the app lessons' `variants/*.patch` (each one wrong line of an app, shown on purpose), generic lines of
  the measuring programs and Part 1 shader lines the pages cite; each was judged so. Page 152's eight `binding++`
  lines are not a compiler name.
- Pictures on pages 142 to 154 (133): 132 identical, every channel of every pixel, to a render made here; the 133rd,
  `142b-step-19.png`, is a capture made here whose timing bars differ by one pixel from a later run's (bars are times),
  and `renders/bars.out`, which the page quotes, reads it unchanged.
- Fixits 141a to 154a: each broken version fails and each fixed version passes; their outputs are runs made here.
- The whole course: pages 142 to 154 and the shipped files of 142 to 154 rebuilt from their sources: the same as the
  course folder. `tools/check_pages.py` all ok; {LINKS} links and anchors, 0 broken; terms (146, none taught twice),
  navigation (223 pages, 0 faults), site index and reviews (39 of 39, 0 faults) rebuilt and checked.
{VERIFY}

## Open (known, not fixed here)

- Lesson 80's test "A region times the work between its begin and its end" can fail on a loaded machine (lavapipe
  CPU time). Left as it is (course owner, 15 December).
"""
ST.write_text(STATUS_FILE, encoding='utf-8', newline='\n')

STATUS_NEW = f"""## LESSONS 142 TO 154 ON WINDOWS, 19 December: EVERY LESSON DONE

Lessons 142 to 154 show runs made on Windows 11 with MSVC 19.51 and the Vulkan SDK 1.4.357 on lavapipe, as Lessons 01
to 141 below, their fixits and shipped files included, and are in the fourth shape (the app lessons 142, 143, 146,
147, 148, 150, 152, 153 and 154 in the mixed shape: a shader step that holds the idea is a "Work it out" step). Each
lesson was redone by one agent and reviewed by another that did not write it; every finding was fixed and
re-checked. With them, all 154 lessons are redone.

Checked 19 December, each run here:
- traces: 13 of 13 lessons hold every check; page code blocks against the traces: 13 of 13;
- answer lines outside the held parts: 0;
- shipped files (`lessons/renders/142` to `154`, 447 files): no trace program, no answer; two empty `words.out` (the
  layer said nothing) kept on purpose; the lines the answer-line scan flags are the app lessons' `variants/*.patch`,
  generic measuring-program lines and cited shader lines, each judged so;
- fixits 141a to 154a: each broken version fails and each fixed version passes; their outputs are runs made here;
- pictures on pages 142 to 154: 133, 132 identical, every channel of every pixel, to a render made here, and one
  capture made here whose timing bars differ by a pixel from a later run's;
- pages: `tools/check_pages.py` all ok; {LINKS} links and anchors, 0 broken; terms (146), navigation (223 pages), site
  index and reviews (39 of 39) rebuilt and checked;
{VERIFY}

"""
CHECK_NEW = """## 19 December: Lessons 142 to 154 redone on Windows; every lesson done

- Lessons 142 to 154, their fixits and the files they ship show runs made on Windows 11 with MSVC 19.51 and the Vulkan
  SDK 1.4.357 on lavapipe, and are in the fourth shape. Each was reviewed by an agent that did not write it. All 154
  lessons are now redone.
- Checks run, their results and what is still open: the tag `lessons-142-154` in the course's git repository, and
  `docs/STATUS.md`.

"""
for rel, anchor, new in (('docs/STATUS.md', '## LESSONS 132 TO 141 ON WINDOWS, 18 December', STATUS_NEW),
                         ('CHECKPOINT-STATUS.md', '## 18 December: Lessons 132 to 141 redone on Windows', CHECK_NEW)):
    p = C / rel
    shutil.copy2(p, BK / p.name)
    t = p.read_text(encoding='utf-8')
    assert t.count(anchor) == 1, rel
    t = t.replace(anchor, new + anchor)
    p.write_text(t, encoding='utf-8', newline='\n')
    print(rel, 'section added')
print('wrote', ST)
