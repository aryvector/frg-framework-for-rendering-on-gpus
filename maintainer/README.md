# Maintaining the FRG course

If you are an AI or a new maintainer: read this page, then RULES.md and WORKING-RULES.md, before changing anything.

This folder holds everything needed to rebuild and check the course from this repo alone: the tools, the briefs, the
batch pipeline, the toolchain set-up and the rules. Nothing outside the repo is needed except the programs listed
under "Set up a machine".

## What is where

| Folder | What it holds | Tracked |
|---|---|---|
| `course/` | the course as the learner gets it: pages, framework (`frg/`), tests, apps, fixits, tools, docs | yes |
| `reference/` | what the pages are built from, never shipped: each lesson's source (`lessons/NN/`), answers, recorded runs, the page builder (`lessonkit/`), the engine reference, fixit sources, reference apps | yes |
| `maintainer/` | this folder: tools, briefs, pipeline, toolchain set-up, rules | yes |
| `hub/` | the FRG Hub desktop app (its own `README.md`) | yes |
| `work/toolchain/` | made by `setup.ps1`: Python venv, Mesa lavapipe, fonts, fc-match, MSVC variables | no |
| `work/scratch/` | every test, snapshot and end check runs here | no |
| `work/reports/` | writers', reviewers' and coordinators' reports of the batches | no |
| `work/backups/` | backups made before changes | no |

| In `maintainer/` | What it is |
|---|---|
| `RULES.md` | the course's teaching and verification rules, with reasons and dates |
| `WORKING-RULES.md` | how to work on the repo: backups, tests, git, privacy |
| `FRG-SPEC.md` | the framework's specification (modules, Result, App, Frame, Run, apps) |
| `setup.ps1`, `requirements.txt`, `toolchain/` | the toolchain set-up |
| `env.sh`, `env-amd.sh` | sourced in Git Bash before every maintainer command |
| `tools/` | the maintainer tools (build, ship, traces, checks, end checks); `tools/frgpaths.py` finds the repo's folders |
| `tools/style4/` | page scans (blockscan, leaks, shipscan, prescan, words, linkcheck), batch sweeps, cost scripts |
| `briefs/` | the batch briefs: runbook, COORD template, writer, reviewer, runner, porter, term table, plans and the cost log |
| `pipeline/` | the batch workflow `frg-lesson-batch.js` and its offline tests `wftests/` |
| `baseline/windows-report.txt` | the last full VerifyWindows report, to compare a new run with |
| `history/` | the course's full status logs to 19 December 2026, from before the move to Windows on; the course keeps only what was checked from 3 December |

Old names still found in comments and in the briefs: `frgtools` is `maintainer/tools`, "the bundle" is `reference/`,
`gpud-course` is `course/`.

## Set up a machine

Needed, installed by hand (Windows 11, x64):

- Visual Studio 2026 Build Tools with "Desktop development with C++" (MSVC 19.51)
- Vulkan SDK 1.4.357 in `C:\VulkanSDK\1.4.357.0` (or set `VULKAN_SDK`)
- Python 3.14 (python.org), Git for Windows (Git Bash), CMake
- Rust, only to build the hub's installer

Then, from the repo root in PowerShell:

```
powershell -ExecutionPolicy Bypass -File maintainer\setup.ps1
```

It downloads three pinned archives and checks each SHA-256: Mesa 25.2.8 (mesa-dist-win, for lavapipe), FriBiDi
1.0.18 (for Pillow's text layout) and DejaVu fonts 2.37. It makes `work/toolchain/` with the venv
(`requirements.txt`), lavapipe, the fonts (Noto Sans is in `toolchain/fonts/`), a small `fc-match.exe` built from
`toolchain/fc-match.cpp`, and `msvc.sh` with the MSVC variables. It ends by printing the repo's folders and one font
lookup. `-Into DIR` makes the toolchain somewhere else (for a test); `FRG_TOOLCHAIN` then points env.sh at it.

Every maintainer command runs in Git Bash, from the repo root, after:

```
source maintainer/env.sh
```

env.sh puts the venv's `python`/`python3`, MSVC and the Vulkan SDK on PATH, makes lavapipe the only Vulkan device
(`VK_DRIVER_FILES`), sets `PYTHONPATH` to `maintainer/tools` and its shims, and pins the shell to 8 of the CPUs
(`tools/lowprio.py`).

Why the fonts and FriBiDi matter: the page figures were measured with Noto Sans and HarfBuzz layout. With another
font, `course/tools/check_diagrams.py` finds over a hundred faults.

## How a page is made

```
reference/lessons/NN/lesson.md       the page source (shape: 4 directives, see reference/lessonkit/lesson.py)
reference/lessons/NN/answer/         the lesson's answer code
reference/lessons/NN/sim/            the recorded per-step test runs ("What you see now")
reference/lessons/NN/renders/        programs whose real outputs the page shows (*.py, *.cpp, *.out)
reference/lessons/NN/diagrams.py     the figures (through reference/lessonkit/svgkit.py)
        |
        |  reference/lessonkit/lesson.py   (maintainer/tools/build_one.py NN runs it, then the page checks)
        v
course/lessons/NN-<name>.html
```

- `maintainer/tools/ship_one.py NN` copies the lesson's renders into `course/lessons/renders/NN/`, except what
  `renders/.noship` lists. `reference/tools/ship_renders.py` writes repo paths in shipped files as placeholders
  (`<your course folder>`, `MAINTAINERS`, `SCRATCH`), so a shipped file never holds this machine's folders.
- `maintainer/tools/resim_one.py NN` records the per-step runs again; only when an engine lesson's answer changes.
- `maintainer/tools/traces.py NN` proves every trace on the page (must end "ALL HOLD").
- The site-wide files are made in `course/` with its own tools: `make_terms.py`, `navigation.py --write`,
  `make_reviews.py`, `make_site_index.py`, `make_docs.py`.

## Rebuild

One page:

```
python maintainer/tools/heavy.py python maintainer/tools/build_one.py 26
cd course && python tools/make_terms.py && python tools/navigation.py --write && python tools/make_reviews.py && python tools/make_site_index.py
```

All pages and the site, without touching the live course, compared byte for byte with it:

```
python maintainer/tools/endcheck/endcheck.py --lessons 01-154 --out work/scratch/all1 --steps snap,rebuild,site
```

It must end with "differ 0" for every step. `--out` must be a new folder each run.

## Checks

- The end checks of a batch, all steps: `endcheck.py --lessons AA-BB --out work/scratch/endNN` (the docstring of
  `tools/endcheck/endcheck.py` lists the steps). The slow one is `verify` (about 30 minutes): VerifyWindows on a
  copy of the course, compared with `--ref-report maintainer/baseline/windows-report.txt`.
- Lessons 76 and 79 run on the AMD card: source `maintainer/env-amd.sh` instead of env.sh for their runs (RULES.md
  section 8).
- Self-tests: `endcheck.py --selftest work/scratch/endcheck-selftest`, `tools/linuxlines.py --selftest`,
  `tools/winport/selftest.py`, and the pipeline's `node maintainer/pipeline/wftests/wftest4.mjs
  maintainer/pipeline/frg-lesson-batch.js` (also wftest5, wftest6).
- Never run course scripts in the live course: copy it under `work/scratch/` and set `FRG_PROGRESS_DIR`
  (WORKING-RULES.md).

## Rework or add a lesson

1. Read RULES.md, then `briefs/WIN5-BRIEF.md` (the writer's steps) and `briefs/WIN5-REVIEW.md` (the reviewer's).
   The finished pages nearest yours are the examples: Lesson 01 for engine lessons; 33-40 for shader lessons; 102 on
   for app lessons.
2. A new lesson goes where it belongs in `reference/syllabus-new.txt`; renumber with `reference/tools/renumber.py`
   (two-phase renames, one merged text pass, `course/docs/RENUMBERING.md`).
3. Write `reference/lessons/NN/`, build with `build_one.py NN`, ship with `ship_one.py NN`, prove the traces with
   `traces.py NN`, scan with `tools/style4/blockscan.py`, `leaks.py`, `shipscan.py`, `words.py`.
4. An independent review, fixes, a re-check, until no E or G finding is open (RULES.md section 13).
5. End checks, then one commit (WORKING-RULES.md, "Git").

## Batches with AI agents

A batch is several lessons written, reviewed, fixed and re-checked by agents at once, run by
`pipeline/frg-lesson-batch.js` as a workflow. Start it by its path, not by a name (a name registry may hold an old
copy), with `repo` set to the repo root:

```
Workflow({scriptPath: "<repo>/maintainer/pipeline/frg-lesson-batch.js",
          args: {repo: "<repo>", lessons: [NN, ...], shader: [...], sheet: true, gate: true, batchIO: true,
                 rounds: 1, workers: 6, coordEdits: true}})
```

Every step from the owner's "Start working on AA-BB lessons" to a clean workspace is in
`briefs/COORDINATOR-RUNBOOK.md`; read it whole first. The porting of the old scripts to Windows is finished (19
December 2026): the porter steps in the briefs are history.

## Costs

`tools/style4/cost/phasecost.py`, `coordcost.py` and `needs.py` read the batch's session transcripts (JSONL). Set
`FRG_TRANSCRIPTS` to the folder that holds them (the assistant's project folder for this repo) before running them.
Results are logged in `briefs/OPTIMIZE-LOG.md`.

## Where things stand

- 19 December 2026: all 154 lessons redone in the fourth shape and run on Windows. Last batch: commit 3d6b8d65, tag
  `lessons-142-154`. The tag messages hold each batch's STATUS (`git tag -l --format='%(contents)' lessons-142-154`).
- The baseline report is from the verify run after the tooling fixes (19 December 2026, in a folder whose path has a
  space and a bracket): reference apps 100 of 102 (76a and 76b need the AMD card), spec checks 42 of 42.
- Not decided: new lessons on loading models (parked by the owner, RULES.md section 14).
- Open trace faults (`endcheck.py --steps item1`, 19 December 2026), none from the repo move:
  - 10: the check that the loader is 1.4.357 fails. A driver update on 15 December put loader 1.4.363 in
    `C:\Windows\System32`, and page 10 still says "the loader is 1.4.357".
  - 29, 38, 40 and 46: six checks quote other lessons' words (pages 76, 143, 130, 120, 56 and 62) that changed when
    those lessons were redone. Each needs its trace claim, or the page that cites it, brought in line.
  - 79 needs the AMD card (`env-amd.sh`); on lavapipe its traces cannot run.
