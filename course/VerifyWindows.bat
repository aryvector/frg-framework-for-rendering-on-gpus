@echo off
REM ===========================================================================
REM  VerifyWindows.bat
REM
REM  Runs every .bat in this course and records what happened: this is how to
REM  find out whether they work on your machine.
REM
REM  Usage:  double-click, or run from a command prompt in this folder.
REM          VerifyWindows.bat --references <folder>   also runs the maintainer bundle's reference apps
REM          through RunApps (test 22). The folder is the unzipped maintainer-references.
REM  Output: windows-report.txt, in this folder. Send that file back.
REM
REM  Nothing here changes your system. It may build into frg\build, which
REM  clean.bat removes, and it writes one text file.
REM
REM  Two Windows facts this script was written the hard way around:
REM    - CALL does not get its own working directory, so a called script that
REM      does "cd /d %~dp0" leaves the shell there. Every test below restores
REM      the folder first.
REM    - A temp file can still be locked by a process the previous script
REM      spawned, so each step writes to its own numbered file. Sharing one
REM      made a failed write silently report the previous step's output.
REM
REM  Each script's output goes to a temp file first, then is appended with
REM  TYPE. Redirecting a CALL straight into the report holds that file open
REM  for the whole call, and vcvars spawns processes that inherit the handle
REM  and keep it locked - after which every later write fails. Found on the
REM  first real Windows run; see docs/STATUS.md.
REM
REM  Deliberately written with the simplest constructs available: no
REM  delayed expansion, no subroutines taking variable arguments, one
REM  redirect per line. Clever batch is hard to debug from a log.
REM
REM  MAINTENANCE: this is the single file that verifies every .bat in the
REM  course. When a later month adds or changes a script, add a numbered
REM  test for it here and update the count in the progress lines. Section 9
REM  lists every .bat found on disk, so an uncovered one shows up in the
REM  report without anybody having to remember.
REM ===========================================================================
cd /d "%~dp0"
set REPORT=%~dp0windows-report.txt
rem Verifying must never write to your progress; step 15 uses a scratch folder.
set FRG_NO_RECORD=1
rem Test 22 needs the maintainer bundle, given as --references <folder> (or --reference).
set "FRG_REFS="
if /I "%~1"=="--references" set "FRG_REFS=%~f2"
if /I "%~1"=="--reference" set "FRG_REFS=%~f2"

echo Writing report to %REPORT%
echo.

echo FRG Windows verification report> "%REPORT%"
>> "%REPORT%" echo Generated %DATE% %TIME%
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo SECTION 1 - ENVIRONMENT>> "%REPORT%"
echo ============================================================>> "%REPORT%"
ver>> "%REPORT%" 2>&1
>> "%REPORT%" echo Architecture: %PROCESSOR_ARCHITECTURE%
>> "%REPORT%" echo Folder: %CD%
echo VULKAN_SDK: [%VULKAN_SDK%]>> "%REPORT%"
echo.>> "%REPORT%"
echo -- tools on PATH -------------------------------------------->> "%REPORT%"
where cl>> "%REPORT%" 2>&1
echo [where cl exit: %errorlevel%]>> "%REPORT%"
where glslangValidator>> "%REPORT%" 2>&1
echo [where glslangValidator exit: %errorlevel%]>> "%REPORT%"
where clang-tidy>> "%REPORT%" 2>&1
echo [where clang-tidy exit: %errorlevel%]>> "%REPORT%"
echo.>> "%REPORT%"
echo -- files present -------------------------------------------->> "%REPORT%"
dir /b *.bat>> "%REPORT%" 2>&1
dir /b frg\*.bat>> "%REPORT%" 2>&1
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 1 - CheckSetup.bat>> "%REPORT%"
echo Expect: a report of what is installed. Should never fail.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [1/27] CheckSetup.bat
set STEP=1
cd /d "%~dp0"
call frg\CheckSetup.bat> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 2 - FindCompiler.bat>> "%REPORT%"
echo Expect: finds Visual Studio via vswhere, or says clearly that>> "%REPORT%"
echo it could not. This one has a known parse-time trap around>> "%REPORT%"
echo errorlevel that I could not test, so read its output closely.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [2/27] FindCompiler.bat
set STEP=2
cd /d "%~dp0"
call frg\FindCompiler.bat> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 3 - TestEngine.bat list>> "%REPORT%"
echo Expect: two lines naming the engine lessons and which have>> "%REPORT%"
echo tests. Should not attempt a build.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [3/27] TestEngine.bat list
set STEP=3
cd /d "%~dp0"
call frg\TestEngine.bat list> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 4 - TestEngine.bat 1, on an empty engine>> "%REPORT%"
echo Expect: "Not implemented yet: lesson 01 needs 9 functions", all under>> "%REPORT%"
echo UniqueHandle.hpp - lesson 01's, not the whole engine's. A long list naming>> "%REPORT%"
echo later lessons means the build still takes every lesson's tests. A compiler>> "%REPORT%"
echo error dump means the build line is wrong; a raw linker dump means the helper>> "%REPORT%"
echo that sorts the list did not run.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [4/27] TestEngine.bat 1    ^(this one compiles, may take a minute^)
set STEP=4
cd /d "%~dp0"
REM The space before > matters: "1>" is cmd for "redirect stream 1", and the argument never arrives.
call frg\TestEngine.bat 1 > "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 5 - TestEngine.bat 2 - a shader lesson, with no engine tests>> "%REPORT%"
echo Expect: "Lesson 02 is a shader lesson, with no engine tests", then which>> "%REPORT%"
echo lessons do have tests. Not a build, not a crash.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [5/27] TestEngine.bat 2
set STEP=5
cd /d "%~dp0"
call frg\TestEngine.bat 2 > "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 6 - TestEngine.bat abc - a non-numeric argument>> "%REPORT%"
echo Expect: a clear message. This is the case most likely to>> "%REPORT%"
echo misbehave, because cmd compares strings and numbers oddly.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [6/27] TestEngine.bat abc
set STEP=6
cd /d "%~dp0"
call frg\TestEngine.bat abc> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 7 - Review.bat>> "%REPORT%"
echo Expect: either clang-tidy findings, or a clear message that>> "%REPORT%"
echo clang-tidy is not installed, or that src\ is empty. All three>> "%REPORT%"
echo are correct outcomes depending on your machine.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [7/27] Review.bat
set STEP=7
cd /d "%~dp0"
call frg\Review.bat> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 8 - clean.bat --dry-run>> "%REPORT%"
echo Expect: lists what it WOULD remove and deletes nothing. If>> "%REPORT%"
echo anything actually disappears, that is a serious bug - say so.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [8/27] clean.bat --dry-run
set STEP=8
cd /d "%~dp0"
call "%~dp0clean.bat" --dry-run> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 9 - build.bat>> "%REPORT%"
echo Expect: builds the app, or a clear message about what is>> "%REPORT%"
echo missing. This one was not covered by the first version of>> "%REPORT%"
echo this script.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [9/27] build.bat
set STEP=9
cd /d "%~dp0"
call frg\build.bat> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 10 - run.bat>> "%REPORT%"
echo Expect: runs the built app, or says it has not been built.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [10/27] run.bat
set STEP=10
cd /d "%~dp0"
call frg\run.bat> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 11 - RunApps.bat list>> "%REPORT%"
echo Expect: names the apps that exist (56a 56b 57a ...). Should not build.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [11/27] RunApps.bat list
set STEP=11
cd /d "%~dp0"
call "%~dp0RunApps.bat" list> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 12 - RunApps.bat 62>> "%REPORT%"
echo Expect: for app 62a, then app 62b, stage 1 reports that frg\src is empty,>> "%REPORT%"
echo clearly. Any other failure is a bug in the harness rather than in your work.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [12/27] RunApps.bat 62
set STEP=12
cd /d "%~dp0"
call "%~dp0RunApps.bat" 62> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 13 - the course helper builds>> "%REPORT%"
>> "%REPORT%" echo Expect: the helper's usage, exit code 0
echo ------------------------------------------------------------>> "%REPORT%"
echo [13/27] the course helper builds
set STEP=13
cd /d "%~dp0"
call tools\course\frgcourse.bat help> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 14 - the course server answers>> "%REPORT%"
echo Expect: a JSON object with results, manual and session>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [14/27] the course server answers
set STEP=14
cd /d "%~dp0"
rem Started in its own titled window and stopped by that title, so a real OpenCourse session is never touched.
REM Through OpenCourse.bat itself, the way you start it; /d avoids quoting a path inside a command.
start "frgcourse-verify" /min /d "%~dp0" OpenCourse.bat 8321 --no-open
timeout /t 2 /nobreak >nul
powershell -NoProfile -Command "try { $c = (Invoke-WebRequest -UseBasicParsing -TimeoutSec 5 http://localhost:8321/api/progress).Content; $c.Substring(0, [Math]::Min(300, $c.Length)) } catch { 'no answer: ' + $_ }"> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
taskkill /fi "WINDOWTITLE eq frgcourse-verify*" /t /f >nul 2>&1
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 15 - recording a result>> "%REPORT%"
echo Expect: two result files in a scratch folder: shader-02.json (pass) and app-56a.json (fail)>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [15/27] recording a result
set STEP=15
cd /d "%~dp0"
set "FRG_PROGRESS_DIR=%TEMP%\frg_verify_progress"
if exist "%FRG_PROGRESS_DIR%" rmdir /s /q "%FRG_PROGRESS_DIR%"
set FRG_NO_RECORD=
> "%TEMP%\frg_verify_file.frag" echo void main() {}
call tools\course\frgcourse.bat record shader 2 pass --passed 4 --file "%TEMP%\frg_verify_file.frag"> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
call tools\course\frgcourse.bat record app 56a fail --error "Stage 1: a test|recorded by VerifyWindows">> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
if errorlevel 1 set STEPRC=%errorlevel%
set FRG_NO_RECORD=1
dir /b "%FRG_PROGRESS_DIR%\results">> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
type "%FRG_PROGRESS_DIR%\results\shader-02.json">> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
type "%FRG_PROGRESS_DIR%\results\app-56a.json">> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
rmdir /s /q "%FRG_PROGRESS_DIR%" >nul 2>&1
set FRG_PROGRESS_DIR=
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 16 - shadertool.bat --check, on lesson 02's reference shader>> "%REPORT%"
echo Expect: shadertool builds itself on first use, then "4 of 4 passing".>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [16/27] shadertool.bat --check    (builds itself on first use, may take a minute)
set STEP=16
cd /d "%~dp0"
> "%TEMP%\frg_verify_l02.frag" echo #version 450
>> "%TEMP%\frg_verify_l02.frag" echo layout(location = 0) out vec4 c;
>> "%TEMP%\frg_verify_l02.frag" echo void main() { c = vec4(1.0, 128.0 / 255.0, 0.0, 1.0); }
call "%~dp0shadertool.bat" --file "%TEMP%\frg_verify_l02.frag" --check shader-specs\lesson02.spec> "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 17 - TestEngine.bat 21 - a later lesson, on an empty engine>> "%REPORT%"
echo Expect: "Not implemented yet. You asked for lesson 21; lesson 01 comes before it and is not finished",>> "%REPORT%"
echo then lesson 01's list, and one line counting the functions still missing up to lesson 21.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [17/27] TestEngine.bat 21
set STEP=17
cd /d "%~dp0"
call frg\TestEngine.bat 21 > "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 18 - TestEngine.bat 8 upto - a number cmd would read as octal>> "%REPORT%"
echo Expect: the same kind of message, for lesson 01. Any "Invalid number" or>> "%REPORT%"
echo "not a valid octal" text from cmd means a comparison lost its guard.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [18/27] TestEngine.bat 8 upto
set STEP=18
cd /d "%~dp0"
call frg\TestEngine.bat 8 upto > "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 19 - TestEngine.bat bonus - the harder problems>> "%REPORT%"
echo Expect: a build, then "Not implemented yet" for lesson 01 - not>> "%REPORT%"
echo "bonus is not a lesson number", which the old script said.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [19/27] TestEngine.bat bonus
set STEP=19
cd /d "%~dp0"
call frg\TestEngine.bat bonus > "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 20 - practice\frame-debugger\build.bat, then the program on your GPU>> "%REPORT%"
>> "%REPORT%" echo Expect: "built practice.exe"; then "wrote ...png" for --bug 0; then for --bug 3
echo --validate, "validation: 0 messages" - the mistake is legal Vulkan, so the layer>> "%REPORT%"
echo must stay silent. Any "validation:" line with a message in it: say so.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [20/27] practice\frame-debugger\build.bat, then practice.exe
set STEP=20
cd /d "%~dp0practice\frame-debugger"
call "%~dp0practice\frame-debugger\build.bat" > "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [build exit code: %STEPRC%]>> "%REPORT%"
REM No parentheses around these: inside a block, cmd reads %errorlevel% before the block runs.
if not exist practice.exe goto :practice_done
"%~dp0practice\frame-debugger\practice.exe" --bug 0 --out "%TEMP%\frg_practice_0.png">> "%REPORT%" 2>&1
echo [exit code: %errorlevel%]>> "%REPORT%"
"%~dp0practice\frame-debugger\practice.exe" --bug 3 --validate --out "%TEMP%\frg_practice_3.png">> "%REPORT%" 2>&1
echo [exit code: %errorlevel%]>> "%REPORT%"
:practice_done
cd /d "%~dp0"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 21 - tools\verify\coopmat\VerifyCoopMat.bat --no-pause>> "%REPORT%"
echo Expect: the shaders compile, coopmat_check.exe builds, and the report ends in>> "%REPORT%"
echo "ALL PASSED, cooperative path included" - or "PASSED, portable path only" if the>> "%REPORT%"
echo GPU does not list the 16 x 16 x 16 shape. A build error: send it.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [21/27] tools\verify\coopmat\VerifyCoopMat.bat
set STEP=21
call "%~dp0tools\verify\coopmat\VerifyCoopMat.bat" --no-pause > "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
cd /d "%~dp0"
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 22 - the reference apps, through RunApps.bat>> "%REPORT%"
echo Expect: with --references, three TestEngine checks - a crash reported as a crash, sanitize>> "%REPORT%"
echo finding a heap overflow, sanitize passing the correct engine - then "every lesson on this GPU: passed",>> "%REPORT%"
echo the whole test suite against the reference engine with none skipped (new: the GPU tests of lessons 10 to>> "%REPORT%"
echo 90 meet a real driver here for the first time; a window opens briefly for lesson 36), then the exerciser, and every>> "%REPORT%"
echo reference app passing all five stages, run on a>> "%REPORT%"
echo scratch copy of this course - your own folder is not touched. Without it: skipped.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [22/27] the reference apps
set STEP=22
if not defined FRG_REFS goto :refs_skipped
if not exist "%FRG_REFS%\VerifyReferenceApps.bat" goto :refs_missing
call "%FRG_REFS%\VerifyReferenceApps.bat" "%~dp0." > "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
cd /d "%~dp0"
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
goto :refs_done
:refs_skipped
echo   skipped: no maintainer bundle given. Run VerifyWindows.bat --references ^<folder^> to include it.>> "%REPORT%"
goto :refs_done
:refs_missing
echo   %FRG_REFS% has no VerifyReferenceApps.bat - is it the unzipped maintainer-references folder?>> "%REPORT%"
:refs_done
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 23 - shadertool's window mode: a window, frames presented, hot reload>> "%REPORT%"
echo Expect: a window opens twice - briefly, then for 20 seconds while this test edits>> "%REPORT%"
echo the shader three times. The log must show "running", then "reloaded", then a>> "%REPORT%"
echo compile error with "keeping previous shader", then "reloaded" again.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [23/27] shadertool's window mode - a window will open
set STEP=23
> "%TEMP%\frg_win.frag" echo #version 450
>> "%TEMP%\frg_win.frag" echo layout(location = 0) out vec4 c;
>> "%TEMP%\frg_win.frag" echo void main() { c = vec4(1.0, 128.0 / 255.0, 0.0, 1.0); }
call "%~dp0shadertool.bat" --file "%TEMP%\frg_win.frag" --frames 120 > "%TEMP%\frg_verify_23a.txt" 2>&1
set STEPRC=%errorlevel%
cd /d "%~dp0"
REM The redirection first: "exit code 0>>" would redirect stream 0 and the line would never reach the report.
>> "%REPORT%" echo -- a window, 120 frames: exit code %STEPRC%
type "%TEMP%\frg_verify_23a.txt">> "%REPORT%" 2>&1
rem Hot reload: shadertool in the background for 20 seconds, by the clock, not a frame count: a fast device draws
rem thousands of frames before the first edit. Three edits two seconds apart.
del "%TEMP%\frg_win_done.txt" 2>nul
> "%TEMP%\frg_win_run.bat" echo @call "%~dp0shadertool.bat" --file "%TEMP%\frg_win.frag" --seconds 20 ^> "%TEMP%\frg_verify_23b.txt" 2^>^&1
>> "%TEMP%\frg_win_run.bat" echo @echo done^> "%TEMP%\frg_win_done.txt"
start "" /b cmd /c "%TEMP%\frg_win_run.bat"
ping -n 4 127.0.0.1 >nul
> "%TEMP%\frg_win.frag" echo #version 450
>> "%TEMP%\frg_win.frag" echo layout(location = 0) out vec4 c;
>> "%TEMP%\frg_win.frag" echo void main() { c = vec4(0.0, 0.5, 1.0, 1.0); }
ping -n 3 127.0.0.1 >nul
> "%TEMP%\frg_win.frag" echo #version 450
>> "%TEMP%\frg_win.frag" echo layout(location = 0) out vec4 c;
>> "%TEMP%\frg_win.frag" echo void main() { c = vec4(0.0, 0.5, 1.0 }
ping -n 3 127.0.0.1 >nul
> "%TEMP%\frg_win.frag" echo #version 450
>> "%TEMP%\frg_win.frag" echo layout(location = 0) out vec4 c;
>> "%TEMP%\frg_win.frag" echo void main() { c = vec4(0.2, 0.2, 0.2, 1.0); }
set WAITED=0
:win_wait
if exist "%TEMP%\frg_win_done.txt" goto :win_done
if %WAITED% GEQ 90 goto :win_done
ping -n 3 127.0.0.1 >nul
set /a WAITED+=2
goto :win_wait
:win_done
cd /d "%~dp0"
echo -- hot reload, after %WAITED% more seconds:>> "%REPORT%"
if not exist "%TEMP%\frg_win_done.txt" echo   shadertool did not finish within 90 seconds - say so.>> "%REPORT%"
type "%TEMP%\frg_verify_23b.txt">> "%REPORT%" 2>&1
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 24 - every lesson's spec on this GPU>> "%REPORT%"
echo Expect: with --references, "42 of 42 checks pass": every spec in shader-specs, 41, against its lesson's answer, Lesson 04's twice, rendered by>> "%REPORT%"
echo shadertool, with their method checks. App lessons are checked through RunApps, not here.>> "%REPORT%"
echo A build error: send it. Without the references folder: skipped.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [24/27] every lesson's spec - this takes a while
set STEP=24
if not defined FRG_REFS goto :specs_skipped
if not exist "%FRG_REFS%\VerifySpecs.bat" goto :specs_missing
call "%FRG_REFS%\VerifySpecs.bat" "%~dp0." > "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
cd /d "%~dp0"
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
goto :specs_done
:specs_skipped
echo   skipped: no maintainer bundle given. Run VerifyWindows.bat --references ^<folder^> to include it.>> "%REPORT%"
goto :specs_done
:specs_missing
echo   %FRG_REFS% has no VerifySpecs.bat - is it the unzipped maintainer-references folder?>> "%REPORT%"
:specs_done
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 25 - FixIt.bat 01a - a fixit, as shipped>> "%REPORT%"
echo Expect: three stages, [1/3] building, [2/3] running, [3/3] judging; the run shows>> "%REPORT%"
echo "uploads: 17 (expected 7)" with MSVC and a FAIL line, and the judge says "Not yet", because>> "%REPORT%"
echo the shipped code is the broken one. A compiler or linker dump: send it.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [25/27] FixIt.bat 01a
set STEP=25
cd /d "%~dp0"
call "%~dp0FixIt.bat" 01a > "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 26 - JudgeTests.bat 52 - a testing lesson, on an empty engine>> "%REPORT%"
echo Expect: "Lesson 52", then that the tests run on your engine up to Lesson 51,>> "%REPORT%"
echo which has not passed yet, so run TestEngine.bat 51 first. Not a build, not a crash.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [26/27] JudgeTests.bat 52
set STEP=26
cd /d "%~dp0"
call "%~dp0JudgeTests.bat" 52 > "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo TEST 27 - Review.bat on the reference engine, in test 22's scratch copy>> "%REPORT%"
echo Expect: with --references, "Reviewing src\ with" and where clang-tidy was found, the lines it warns about, what>> "%REPORT%"
echo the checks named mean, then a count of suggestions: clang-tidy 22 made 253 on the reference engine (3 December). It reads>> "%REPORT%"
echo frg\third_party and the Vulkan SDK's headers as system headers and does not review them.>> "%REPORT%"
echo A line naming VulkanSDK\Include or third_party: send it. Another version may count differently. "could not read all of your code" with errors under it: send it.>> "%REPORT%"
echo "clang-tidy is not installed" means it was found nowhere. Without the references folder: skipped.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
echo [27/27] Review.bat on the reference engine
set STEP=27
if not defined FRG_REFS goto :review_skipped
if not exist "%TEMP%\frg_reference_apps\frg\Review.bat" goto :review_missing
call "%TEMP%\frg_reference_apps\frg\Review.bat" > "%TEMP%\frg_verify_%STEP%.txt" 2>&1
set STEPRC=%errorlevel%
cd /d "%~dp0"
type "%TEMP%\frg_verify_%STEP%.txt">> "%REPORT%" 2>&1
echo [exit code: %STEPRC%]>> "%REPORT%"
goto :review_done
:review_skipped
echo   skipped: no maintainer bundle given. Run VerifyWindows.bat --references ^<folder^> to include it.>> "%REPORT%"
goto :review_done
:review_missing
echo   test 22 left no scratch copy in %TEMP%\frg_reference_apps, so there is nothing to review.>> "%REPORT%"
:review_done
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo SECTION 9 - COVERAGE>> "%REPORT%"
echo ============================================================>> "%REPORT%"
echo Every .bat file in the course, and whether a test above runs it.>> "%REPORT%"
echo A "NOT covered" line means this script needs extending - say so.>> "%REPORT%"
echo ------------------------------------------------------------>> "%REPORT%"
cd /d "%~dp0"
set "VROOT=%~dp0"
for /f "delims=" %%F in ('dir /b /s *.bat') do call :cover "%%F"
echo.>> "%REPORT%"

echo ============================================================>> "%REPORT%"
echo END OF REPORT>> "%REPORT%"
echo ============================================================>> "%REPORT%"

echo.
echo ------------------------------------------------------------
echo  Done. Report written to:
echo    %REPORT%
echo.
echo  Send that file back.
echo.
echo  It contains: your Windows version, this folder's path, the
echo  paths of any compilers found, and the output of the scripts.
echo  Nothing else. Open it first if you want to check.
echo ------------------------------------------------------------
echo.
pause
exit /b 0

REM ---------------------------------------------------------------------------
REM One line of the coverage section. Paths are compared relative to the course folder,
REM because two different scripts are both called build.bat.
REM ---------------------------------------------------------------------------
:cover
set "REL=%~1"
call set "REL=%%REL:%VROOT%=%%"
set "MARK=NOT covered"
for %%C in (frg\CheckSetup.bat frg\FindCompiler.bat frg\TestEngine.bat frg\Review.bat clean.bat frg\build.bat frg\run.bat RunApps.bat shadertool.bat OpenCourse.bat tools\course\frgcourse.bat practice\frame-debugger\build.bat tools\verify\coopmat\VerifyCoopMat.bat FixIt.bat JudgeTests.bat) do if /I "%REL%"=="%%C" set "MARK=covered    "
if /I "%REL%"=="VerifyWindows.bat" set "MARK=this script"
>> "%REPORT%" echo   %MARK%  %REL%
exit /b 0
