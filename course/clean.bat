@echo off
setlocal enabledelayedexpansion
REM ---------------------------------------------------------------------------
REM  clean.bat - remove build output. Never touches anything you wrote.
REM
REM    clean.bat            remove build artefacts
REM    clean.bat --dry-run  show what would go, remove nothing
REM
REM  Safe by construction: only known build directories and artefact patterns
REM  are removed. frg\src, frg\app, include and tests are never touched.
REM ---------------------------------------------------------------------------
cd /d "%~dp0"
set DRY=0
if /I "%~1"=="--dry-run" set DRY=1
set /a REMOVED=0

echo.
echo Cleaning build output
echo.

call :dropdir frg\build
call :dropdir shadertool\build
call :dropdir tools\course\build
REM Each fixit's build\ (its program, logs and picture); your fixes are the files beside it, and stay.
for /d %%D in (fixit\*) do call :dropdir "%%D\build"
REM Each testing lesson's build\ (JudgeTests.bat's objects and programs); your MyTests.cpp is beside it, and stays.
for /d %%D in (testing\*) do call :dropdir "%%D\build"
REM Each app's Build\ (its program and build logs) and Output\ (its runs' logs, summaries and captures), and the
REM framework objects RunApps keeps for every app. Your Source\ is never touched.
for /d %%D in (Apps\*) do call :dropdir "%%D\Build"
for /d %%D in (Apps\*) do call :dropdir "%%D\Output"
call :dropdir Apps\.frg
REM Your projects' Build\ and the runs RunProject.bat made (Output\RunProject); your Source\, notes and other
REM output stay.
for /d %%D in (Projects\*) do call :dropdir "%%D\Build"
for /d %%D in (Projects\*) do call :dropdir "%%D\Output\RunProject"
call :dropdir frg\CMakeFiles
call :dropdir shadertool\CMakeFiles
call :dropfile frg\CMakeCache.txt
call :dropfile frg\cmake_install.cmake
call :dropfile frg\CTestTestfile.cmake
call :dropfile shadertool\CMakeCache.txt
call :dropfile shadertool\cmake_install.cmake
call :dropfile frg\compile_commands.json
call :dropfile shadertool\compile_commands.json
call :dropfile shadertool\.frg_check.png
call :dropfile .frg_check.png
REM The picture a check leaves where it was run, if that was a fixit's folder.
for /d %%D in (fixit\*) do call :dropfile "%%D\.frg_check.png"
REM The frame-debugger practice program; the pictures you render with it are yours, and stay.
call :dropfile practice\frame-debugger\practice.exe
call :dropfile practice\frame-debugger\Practice.obj
REM Lesson 153's hardware check builds here; its coopmat_report.txt is yours, and stays.
call :dropfile tools\verify\coopmat\coopmat_check.exe
call :dropfile tools\verify\coopmat\build153.obj
call :dropfile tools\verify\coopmat\build.log
call :dropfile tools\verify\coopmat\shaders.log
call :dropfile tools\verify\coopmat\windows153.raw

REM Compiled shaders, wherever they ended up.
for /r %%F in (*.spv) do call :dropfile "%%F"

echo.
if %REMOVED%==0 echo   Nothing to clean.
if not %REMOVED%==0 if %DRY%==1 echo   %REMOVED% item^(s^) would be removed. Run without --dry-run to do it.
if not %REMOVED%==0 if %DRY%==0 echo   %REMOVED% item^(s^) removed.
echo.
echo   Your work in frg\src, frg\app, Apps\*\Source, Projects\*\Source and shader files was not touched.
echo.
goto :eof

:dropdir
if not exist "%~1\" goto :eof
REM Plain lines, not ( ... ) blocks: a path such as "course (1)" holds a ")" that would end the block early.
if %DRY%==1 echo   would remove  %~1
if %DRY%==0 rmdir /s /q "%~1"
if %DRY%==0 echo   removed  %~1
set /a REMOVED+=1
goto :eof

:dropfile
if not exist "%~1" goto :eof
if %DRY%==1 echo   would remove  %~1
if %DRY%==0 del /q "%~1"
if %DRY%==0 echo   removed  %~1
set /a REMOVED+=1
goto :eof
