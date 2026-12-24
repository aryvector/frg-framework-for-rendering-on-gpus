# How to work on this repo

These are the owner's standing rules for anyone who changes the repo, person or AI. They come from the owner's own
words during the work (December 2026). The course's teaching rules are in `RULES.md`; the commands are in
`README.md`.

## Safety

- **Back up before every change.** Move what you replace or remove into a trash folder (for example
  `work/trash-<date>/`), never delete it. Empty the trash only at the end of a job, once everything is checked.
- **Never test in the live course.** Course scripts (`TestEngine.bat`, `FixIt.bat`, `RunApps.bat`, `JudgeTests.bat`,
  `shadertool`, `clean.bat`) write build folders and progress files. Run them in a scratch copy of the course under
  `work/scratch/`, with `FRG_PROGRESS_DIR` set to a folder in that copy. `verify_fixits.py` writes its outputs into
  `reference/`: run it from a scratch copy of `reference/` too.
- **Python only from script files.** Write the script to a file, then run it. No `python -c`, no `python -`, no
  Python in a shell heredoc. Why: inline Python has hung twice, and a Bash heredoc turns a double backslash into a
  single one, which silently changed regexes.
- **Junctions:** remove one only with `cmd //c rmdir PATH`, never with `rm -rf` (that deletes the target's files).
- **No git repo inside `course/`.** It would ship to learners.
- **The owner's website folder is read only.** Never change anything there.

## Fix or ask

- **Fix clear bugs directly** (7 December): a wrong path, a crash, a wrong output in a course tool, a maintainer tool
  or the hub. Back up, fix, test, and name the fix in the next commit message.
- **Ask the owner first for sensitive things:** security trade-offs, anything that changes what learners see on a
  finished page, deleting data, git history or the remote, or a design the owner decided.
- **Report a block at once** (8 December). If work is blocked, an agent dies, or a decision is needed, tell the owner
  right away, with what is blocked and what decision is needed. Do not wait to be asked. Otherwise work quietly and
  report at the end.

## Git

- Author and committer: `Ary <70763668+aryvector@users.noreply.github.com>`. No `Co-Authored-By` line, and no mention
  of any AI or assistant in commit messages, tag messages or pull requests (19 December: the owner wants only their
  account shown on GitHub).
- Commit messages in plain words. One commit per piece of work.
- Each finished batch of lessons is one commit plus an annotated tag `lessons-AA-BB` whose message is the batch's
  STATUS file (`git tag -a lessons-AA-BB --cleanup=verbatim -F STATUS.md`).
- **Push only when the owner says so.** Commit, then ask.
- The repo is private on GitHub (`aryvector/frg-framework-for-rendering-on-gpus`, branch `main`).

## Personal information

- No real name, no personal email, no machine account name in any tracked file, page, output or picture. Outputs that
  hold a user folder must show it as `C:\Users\you\...` or `%TEMP%`, and on Linux as `/home/you/...` or `/tmp`.
- The hub installer must be built with `RUSTFLAGS=--remap-path-prefix=%USERPROFILE%=~`, or the program holds the
  account name.

## The learner and AI

- The learner never deals with an AI while taking the course. No page, README, message or tool output a learner sees
  may tell them to ask an AI, and no step may need one.
- The learner works alone. A tool message tells them what to do themselves (for example "see docs\WINDOWS-SETUP.md,
  Troubleshooting"), never to send output to someone.

## Batches of lessons

- A batch starts only when the owner says "Start working on AA-BB lessons", and covers only that range.
- No night runs: a batch that cannot finish in the day stops at a clean point and resumes the next day.
- The runbook is `maintainer/briefs/COORDINATOR-RUNBOOK.md`: read it whole before a batch.
- After each batch is pushed, leave a clean workspace without being asked: `maintainer/tools/clear_scratch.py endNN
  --do` (keeps the last verify report for the next `--ref-report`), empty the trash, and `git status --ignored` shows
  nothing outside the ignored learner and build folders. `course/progress/` holds only `README.md`.
- The owner may be using the computer (games) while a batch runs. No window may pop up: every window run goes through
  `maintainer/tools/heavy.py` (hidden desktop). On Linux it is an invisible X display
  (`Xvfb :97`, then `DISPLAY=:97` with `WAYLAND_DISPLAY` unset). `maintainer/env.sh` pins batch processes to logical CPUs 0-7 and, when
  the file `maintainer/tools/LOWPRIO` exists, also lowers their priority.

## If you use AI agents

- Judgment work (writing lessons, fixing answers, design, deciding) goes to the strongest model. Mechanical work
  (runs, captures, re-checks, tool tests) goes to a smaller model with exact numbered steps: commands, expected
  results, where to write, when to stop (owner, 7 December).
- The owner chose the models: Opus for the session, writers and fixers; Sonnet for reviewers, re-checkers and
  runners. Not Fable (19 December). Check the session's model before a batch.
- At most 6 agents at once.
- An agent prompt that commits must carry the Git rules above.

## Windows notes

- Work in Git Bash with `source maintainer/env.sh` first. Never use the Microsoft Store `python3`; env.sh puts the
  toolchain's venv first.
- A course `.bat` run from Git Bash needs Git's Unix folders off PATH, or `find` walks the whole drive: use
  `maintainer/tools/wintools.py` `bat_env`, or put `set "PATH=%SystemRoot%\System32;%PATH%"` at the top of a run.bat.
- Inside `for /f ('...')` in a .bat, never quote the first token: `cmd /c` strips the quotes and the line breaks.
