@echo off
setlocal
REM ---------------------------------------------------------------------------
REM  GetNewLessons.bat - take the course's new lessons with git, keeping your work.
REM
REM    GetNewLessons.bat
REM
REM  Runs "git pull --ff-only" in your clone, then brings your copies of the fixits and MyTests.cpp files up to date
REM  (tools\course\MyCopies.ps1): a copy you have not changed takes the course's new version; one you have changed
REM  is kept, and you are told how to take the new one. Your engine, apps, shaders, notes and progress are files git
REM  does not track, so the pull leaves them alone.
REM
REM  Once, in a clone from before 14 December 2026, when git still tracked fixit\ and testing\*\MyTests.cpp: your
REM  changes there are put aside with git stash, the pull moves the course's versions to originals\, and then each
REM  fixit folder you changed and each MyTests.cpp you changed comes back where it was, as files git now ignores.
REM ---------------------------------------------------------------------------
cd /d "%~dp0"
where git >nul 2>&1
if errorlevel 1 goto :no_git
git rev-parse --is-inside-work-tree >nul 2>&1
if errorlevel 1 goto :no_clone

set "STASHED="
git ls-files --error-unmatch -- fixit >nul 2>&1
if errorlevel 1 goto :pull
git diff --quiet HEAD -- fixit "testing/*/MyTests.cpp"
if not errorlevel 1 goto :pull
echo   Putting your changed fixits and tests aside for the pull (git stash)...
git stash push -q -m "GetNewLessons: your fixits and tests" -- fixit "testing/*/MyTests.cpp"
if errorlevel 1 goto :stash_failed
set "STASHED=1"

:pull
echo   git pull --ff-only
git pull --ff-only
if errorlevel 1 goto :pull_failed
if not defined STASHED goto :copies
REM Each changed file's fixit folder comes back whole (or the MyTests.cpp alone), then leaves git's index: git ignores it now.
set "RESTORED="
set "RESTORE_FAILED="
for /f "delims=" %%P in ('git diff --name-only --relative stash@{0}~1 stash@{0}') do call :restore "%%P"
REM The stash is the only other copy of your changes: it goes only when every one of them is back.
if defined RESTORE_FAILED goto :restore_failed
if not defined RESTORED goto :restore_failed
git stash drop -q
echo   Your changed fixits and tests are back where they were.

:copies
echo.
powershell -NoProfile -ExecutionPolicy Bypass -File tools\course\MyCopies.ps1 all
if errorlevel 1 exit /b 1
echo.
echo   Up to date. Your work is where it was.
exit /b 0

REM :restore <path> - fixit/NNx-name/... gives the folder fixit/NNx-name; testing/NN-name/MyTests.cpp gives itself
:restore
for /f "tokens=1,2 delims=/" %%A in ("%~1") do (
    if /I "%%A"=="fixit" (
        git checkout -q stash@{0} -- "fixit/%%B" || set "RESTORE_FAILED=1"
        git reset -q -- "fixit/%%B"
    ) else (
        git checkout -q stash@{0} -- "%~1" || set "RESTORE_FAILED=1"
        git reset -q -- "%~1"
    )
)
set "RESTORED=1"
exit /b 0

:restore_failed
echo.
echo   Not every changed file could be put back. Your changes are kept in git's stash: "git stash list" shows it,
echo   "git checkout stash@{0} -- fixit" puts its fixits back. Nothing is lost.
exit /b 1

:pull_failed
if defined STASHED git stash pop -q
echo.
echo   The pull did not finish: git's message above says why. Your files are as they were.
echo   "Not possible to fast-forward" means your clone has commits of its own: merge them with git yourself.
exit /b 1

:stash_failed
echo   git stash did not work: git's message above says why. Nothing was pulled; your files are as they were.
exit /b 1

:no_git
echo   GetNewLessons.bat needs git: https://git-scm.com/download/win
exit /b 1
:no_clone
echo   This course folder is not a git clone, so there is nothing to pull. New lessons come with a new download.
exit /b 1
