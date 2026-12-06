@echo off
REM ---------------------------------------------------------------------------
REM  FindCompiler.bat - locate a C++ compiler and put it on PATH.
REM
REM  Called by TestEngine.bat and build.bat. Can also be run directly to see what
REM  it finds:   FindCompiler.bat
REM
REM  On Windows, cl.exe is only on PATH inside a "Developer Command Prompt for
REM  Visual Studio". From a plain cmd window it is absent even when Visual
REM  Studio is installed, because several versions can coexist and each needs
REM  different environment variables. This script does what that command prompt
REM  does: it asks vswhere where Visual Studio is, then runs its vcvars script.
REM
REM  Sets FRG_CXX to cl, and FRG_COMPILER_FOUND to 1.
REM
REM  Implementation note: this file uses goto rather than nested parentheses on
REM  purpose. Inside a parenthesised block, %errorlevel% is substituted when the
REM  block is parsed rather than when it runs, so a check placed after a `call`
REM  sees the value from before the call. Using `if errorlevel N` and goto
REM  avoids that entirely.
REM ---------------------------------------------------------------------------
set FRG_COMPILER_FOUND=0
set FRG_CXX=
set FRG_VSPATH=
set FRG_VCVARS=

REM --- 1. Already available? ---------------------------------------------
where cl >nul 2>&1
if not errorlevel 1 goto :found_cl

REM --- 2. Locate Visual Studio via vswhere --------------------------------
set "FRG_VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%FRG_VSWHERE%" goto :have_vswhere
set "FRG_VSWHERE=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%FRG_VSWHERE%" goto :have_vswhere
goto :none

:have_vswhere
REM Through a file rather than for /f: for /f runs the command with cmd /c, whose quote
REM handling can strip the quotes from a path containing "(x86)", and vswhere never runs.
"%FRG_VSWHERE%" -latest -products * -property installationPath >"%TEMP%\frg_vspath.txt" 2>nul
set /p FRG_VSPATH=<"%TEMP%\frg_vspath.txt"
if not defined FRG_VSPATH goto :none

REM vcvars64 is the usual one. vcvarsall with an argument covers older layouts
REM and cross-compilation hosts such as ARM64 machines.
set "FRG_VCVARS=%FRG_VSPATH%\VC\Auxiliary\Build\vcvars64.bat"
if exist "%FRG_VCVARS%" goto :run_vcvars
set "FRG_VCVARS=%FRG_VSPATH%\VC\Auxiliary\Build\vcvarsall.bat"
if exist "%FRG_VCVARS%" goto :run_vcvarsall
goto :none

:run_vcvars
set FRG_VCVARS_ARG=
goto :vcvars_child

:run_vcvarsall
set FRG_VCVARS_ARG=x64
goto :vcvars_child

:vcvars_child
REM Visual Studio's script runs in a child cmd, and its environment is copied back: a failure
REM inside it then ends only the child, not every batch file in the chain. The child runs a
REM two-line helper written to TEMP, so no command has to be quoted inside another - nested
REM quotes around a path holding "(x86)" are exactly what cmd /c mishandles. The helper saves
REM the environment whatever the script returns.
echo setting up the Visual Studio environment...
REM Visual Studio's script starts its telemetry helper, vctip.exe, which inherits the log's handle and keeps it
REM open for a while: a second build straight after the first then could not write the log, and found no cl.
REM So no telemetry, and a log of this run's own.
set "VSCMD_SKIP_SENDTELEMETRY=1"
set "FRG_VCLOG=%TEMP%\frg_vcvars_%RANDOM%%RANDOM%.log"
set "FRG_VCRUN=%TEMP%\frg_vcvars_run.bat"
set "FRG_VCENV=%TEMP%\frg_vcvars_env.txt"
if exist "%FRG_VCENV%" del "%FRG_VCENV%"
> "%FRG_VCRUN%" echo @call "%FRG_VCVARS%" %FRG_VCVARS_ARG% ^>"%FRG_VCLOG%" 2^>^&1
>> "%FRG_VCRUN%" echo @set ^>"%FRG_VCENV%"
cmd /d /c "%FRG_VCRUN%"
if not exist "%FRG_VCENV%" goto :vcvars_noenv
for /f "usebackq delims=" %%v in ("%FRG_VCENV%") do set "%%v"
where cl >nul 2>&1
if not errorlevel 1 goto :found_cl
goto :vcvars_failed

:vcvars_noenv
echo.
echo   Visual Studio's environment script ran - its log is below - but its settings
echo   could not be read back. That is a problem in this course's script, not in your
echo   setup: please send this whole output. The helper it ran was:
echo     %FRG_VCRUN%
if exist "%FRG_VCRUN%" type "%FRG_VCRUN%"
echo   --- the environment script's log ---
if exist "%FRG_VCLOG%" type "%FRG_VCLOG%"
echo   ------------------------------------
echo.
goto :none

:vcvars_failed
echo.
echo   Visual Studio was found at:
echo     %FRG_VSPATH%
echo   but running its environment script did not make cl.exe available.
echo.
echo   If the log below ends "Environment initialized", the tools ARE installed and
echo   this is the course's script at fault - please send this output. Otherwise,
echo   the most likely cause is that the C++ tools are not installed. Visual
echo   Studio installs the IDE and the C++ compiler separately, and the
echo   compiler comes with the "Desktop development with C++" workload.
echo.
echo   To add it: open "Visual Studio Installer" from the Start menu, press
echo   Modify, tick "Desktop development with C++", then Modify again.
echo.
echo   What the environment script printed is in:
echo     %FRG_VCLOG%
echo.
echo   --- the end of that log ---
if exist "%FRG_VCLOG%" type "%FRG_VCLOG%"
echo   ---------------------------
echo.
goto :none

:found_cl
set FRG_CXX=cl
set "FRG_CL_PATH="
for /f "delims=" %%p in ('where cl 2^>nul') do if not defined FRG_CL_PATH set "FRG_CL_PATH=%%p"
echo   compiler: %FRG_CL_PATH%
set FRG_COMPILER_FOUND=1
goto :done

:none
echo.
echo   No C++ compiler found.
echo.
echo   If Visual Studio is installed, it is almost certainly missing the C++
echo   tools. Open "Visual Studio Installer", press Modify, and tick
echo   "Desktop development with C++".
echo.
echo   If it is not installed, Build Tools is the smaller download:
echo     https://visualstudio.microsoft.com/downloads/
echo     under "Tools for Visual Studio" - "Build Tools for Visual Studio"
echo.
goto :done

:done
REM When run directly rather than called, say what was found.
if "%0"=="%~f0" if "%FRG_COMPILER_FOUND%"=="1" echo found compiler: %FRG_CXX%
if "%FRG_COMPILER_FOUND%"=="1" goto :eof
exit /b 1
