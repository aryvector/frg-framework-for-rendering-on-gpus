@echo off
REM shadertool.bat --file shader.frag [--vert v.vert] [other flags]
REM Builds shadertool on first use, and again when its source has changed (a git pull
REM that brings a fixed shadertool), then runs it from YOUR current directory, so
REM relative paths (your shader, a spec, --out) mean what you typed.
REM
REM It used to cd into shadertool\ first, which made every relative path resolve
REM from the wrong place: "--check shader-specs\lesson02.spec" from the course
REM root failed with "cannot open spec file".
REM
REM The build log goes to a file, not to nul: Visual Studio prints its compile
REM errors on standard output, so a build sent to nul failed with no message at all.
REM Labels rather than ( ) blocks, so a ")" in the course's path cannot end a block.
setlocal
REM CMake takes an RC variable as the resource compiler; the scripts that call this one keep an exit code in RC.
set "RC="
set "TOOL=%~dp0shadertool"
REM It builds again when a source differs from the copy kept beside the exe at the last build, as frgcourse.bat does.
REM shortcut: third_party\ (GLFW and the headers) is not compared; if the course ever updates it, say "run clean.bat".
set "FROM=%TOOL%\build\built-from"
set "BUILD="
for %%F in ("%TOOL%\src\*.cpp" "%TOOL%\src\*.hpp" "%TOOL%\CMakeLists.txt" "%~dp0tools\course\Progress.hpp") do fc /b "%%~fF" "%FROM%\%%~nxF" >nul 2>&1 || set "BUILD=again"
if not exist "%TOOL%\build\Release\shadertool.exe" if not exist "%TOOL%\build\shadertool.exe" set "BUILD=first"
if not defined BUILD goto :run

if "%BUILD%"=="first" echo building shadertool (first run only; GLFW is built too if it is not installed)...
if "%BUILD%"=="again" echo building shadertool again: its source has changed since the last build...
set "STLOG=%TEMP%\shadertool-build.log"
cmake -S "%TOOL%" -B "%TOOL%\build" -DCMAKE_BUILD_TYPE=Release> "%STLOG%" 2>&1
if errorlevel 1 goto :build_failed
cmake --build "%TOOL%\build" --config Release>> "%STLOG%" 2>&1
if errorlevel 1 goto :build_failed
if not exist "%FROM%" mkdir "%FROM%"
for %%F in ("%TOOL%\src\*.cpp" "%TOOL%\src\*.hpp" "%TOOL%\CMakeLists.txt" "%~dp0tools\course\Progress.hpp") do copy /y "%%~fF" "%FROM%\" >nul

:run
if exist "%TOOL%\build\Release\shadertool.exe" goto :run_release
"%TOOL%\build\shadertool.exe" %*
exit /b %errorlevel%
:run_release
"%TOOL%\build\Release\shadertool.exe" %*
exit /b %errorlevel%

:build_failed
echo.
echo   shadertool did not build. The lines that matter:
echo.
findstr /i /r /c:"error" /c:"not found" /c:"not recognized" "%STLOG%"
echo.
echo   Full log: %STLOG%
echo   If the lines above do not explain it, see docs\WINDOWS-SETUP.md, "If something still fails".
exit /b 1
