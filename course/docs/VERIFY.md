# Verifying the course on your machine

Everything in the course was measured on one device: lavapipe, a CPU emulating a GPU. These are the checks that need
yours. `VerifyWindows.bat` runs all of them (twenty-seven tests) and writes `windows-report.txt`; send back that file.
On Linux it is `./VerifyLinux.sh` and `linux-report.txt`, and each script below ends in `.sh`.

## 1 · Lesson 153's cooperative path

**Double-click `tools\verify\coopmat\VerifyCoopMat.bat`**, or run it from any terminal. It compiles its own shaders with
the Vulkan SDK (1.3.255 or newer), builds, runs, and waits for a key before closing. The report is saved as
`tools\verify\coopmat\coopmat_report.txt`. `VerifyWindows.bat` runs it too, as test 21.

| Last line | Meaning |
|---|---|
| `ALL PASSED, cooperative path included` | Verified on your GPU. |
| `PASSED, portable path only: this device cannot run the cooperative path` | Your GPU does not list the shape the lesson uses, 16 × 16 × 16; the cooperative path is still untested there. |
| `FAILED` | The lines above it say which check failed. |
| The build failed | The compiler's messages are printed — send them. |

## 2 · The engine's tests on your GPU

With your engine written, `TestEngine.bat` with no lesson runs every lesson's tests: 74 lessons have tests, 1325 in all,
9 of them the optional harder problems that `TestEngine.bat bonus` runs. Some need a feature your GPU may lack, and are
skipped with the reason: on lavapipe, 7 of the 1316 are skipped.

On lavapipe the reference engine fails one test in every recorded run: Lesson 80's timing test. A CPU
device's timestamps are noisy under load, and its 65,535 groups can time faster than its one. The run shows it as
`FAILED   A region times the work between its begin and its end` and ends `1308 of 1309 passing.`

With the maintainer bundle, `VerifyWindows.bat --references <folder>` runs them against the reference engine, as test 22,
on a scratch copy of the course.

## 3 · The reference apps and the specs (maintainers)

`VerifyWindows.bat --references <the unzipped maintainer-references folder>` adds test 22: the engine's tests against the
reference engine, the engine exerciser, and every reference app through the real `RunApps.bat`, all five stages, on a
scratch copy of the course. Test 24 checks every shader lesson's spec on your GPU, rendered by shadertool. Test 27 runs
`Review.bat` on the reference engine in test 22's copy.
