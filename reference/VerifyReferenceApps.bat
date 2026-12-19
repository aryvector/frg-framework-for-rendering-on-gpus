@echo off
setlocal enabledelayedexpansion
REM ---------------------------------------------------------------------------
REM  VerifyReferenceApps.bat <course folder> [lesson ...]
REM
REM  Runs the reference apps through the course's real RunApps.bat, on a scratch copy of the course in
REM  %TEMP%\frg_reference_apps, so your course folder is never touched. The scratch copy gets the reference engine
REM  exactly as verify_engine.sh assembles it: the course's headers with the reference template headers laid over
REM  them, and refimpl.cpp in frg\src\Reference. Then each app lesson's two finished apps, reference_apps\NNa\Source and
REM  NNb\Source, in Apps\NNa\Source and Apps\NNb\Source. Every app lesson has its two apps now (23 November); the
REM  older single-app path below (reference_apps\lessonNN in apps\lessonNN) is used by no lesson. The six lessonNN
REM  folders still in reference_apps are the old apps' shaders that Lessons 62, 97, 120, 121 and 122's measurements read.
REM  A reference app passes only if RunApps reports all five stages passed.
REM
REM  Called by VerifyWindows.bat --references (test 22); runs on its own too. Exit code 0 only if all pass.
REM  The two Windows rules VerifyWindows learned: every lesson's output goes to its own numbered temp file, appended
REM  with TYPE; and the folder is restored after every CALL, because a called script's cd leaves the caller there.
REM ---------------------------------------------------------------------------
set "BUNDLE=%~dp0"
if "%~1"=="" goto :usage
set "COURSE=%~f1"
REM A trailing backslash would end up before robocopy's closing quote and escape it ("C:\course\" fails).
if "%COURSE:~-1%"=="\" set "COURSE=%COURSE:~0,-1%"
if not exist "%COURSE%\RunApps.bat" goto :no_course
shift
set "SCRATCH=%TEMP%\frg_reference_apps"
echo   scratch copy: %SCRATCH%
if exist "%SCRATCH%" rmdir /s /q "%SCRATCH%"
robocopy "%COURSE%" "%SCRATCH%" /E /XD "%COURSE%\frg\build" /NFL /NDL /NJH /NJS /NP >nul
set "RC=%errorlevel%"
if %RC% GEQ 8 goto :copy_failed
REM The reference template headers, laid over the shipped ones in their module folders.
xcopy /e /i /y /q "%BUNDLE%engine_reference\include" "%SCRATCH%\frg\include" >nul
del /s /q "%SCRATCH%\frg\src\*.cpp" >nul 2>&1
REM In a module folder of its own, as a learner's would be (RunApps.bat builds frg\src\*.cpp and frg\src\<Module>\*.cpp).
mkdir "%SCRATCH%\frg\src\Reference" 2>nul
copy /y "%BUNDLE%engine_reference\refimpl.cpp" "%SCRATCH%\frg\src\Reference\" >nul
set FRG_NO_RECORD=1
set /a PASS=0
set /a TOTAL=0
if not "%~1"=="" goto :named
call :exerciser
cd /d "%BUNDLE%"
call :fault "a crash is reported as a crash" "/DFRG_REFERENCE_CRASH" "5" "the test crashed"
cd /d "%BUNDLE%"
call :fault "sanitize finds a heap overflow" "/DFRG_REFERENCE_OVERFLOW" "5 sanitize" "ERROR: AddressSanitizer"
cd /d "%BUNDLE%"
call :fault "sanitize passes the correct engine" "" "5 sanitize" "clean"
REM Every lesson's tests, the GPU tests among them, against the reference engine on this GPU (added 28 September: until then
REM only Lesson 05 ran here, so the GPU tests of Lessons 10 to 119 had never met a real driver).
call :suite
cd /d "%BUNDLE%"
REM Every app lesson: its two apps where they are in that form (reference_apps\NNa and NNb), else its older app.
for /d %%D in ("%BUNDLE%reference_apps\*a") do if exist "%%D\Source\" call :app %%~nxD
for /d %%D in ("%BUNDLE%reference_apps\*b") do if exist "%%D\Source\" call :app %%~nxD
for /d %%D in ("%BUNDLE%reference_apps\lesson*") do (
    set "NAME=%%~nxD"
    set "NAME=!NAME:lesson=!"
    if not exist "%BUNDLE%reference_apps\!NAME!a\Source\" call :one !NAME!
)
goto :summary
:named
if "%~1"=="" goto :summary
call :one %~1
shift
goto :named

:summary
echo.
echo   !PASS! of !TOTAL! reference apps passing
if !TOTAL! EQU 0 exit /b 1
if !PASS! EQU !TOTAL! exit /b 0
exit /b 1

REM %1 a lesson (56: its two apps, or its older single app) or one app (56a).
:one
set "ONE=%~1"
if "!ONE:~-1!"=="a" goto :app
if "!ONE:~-1!"=="b" goto :app
if exist "%BUNDLE%reference_apps\%1a\Source\" (
    call :app %1a
    if exist "%BUNDLE%reference_apps\%1b\Source\" call :app %1b
    goto :eof
)
set /a TOTAL+=1
if not exist "%BUNDLE%reference_apps\lesson%1" (echo   lesson %1: no reference app & goto :eof)
xcopy /y /q /e /i "%BUNDLE%reference_apps\lesson%1\*" "%SCRATCH%\apps\lesson%1\" >nul
set "LOG=%TEMP%\frg_refapp_%1.txt"
call "%SCRATCH%\RunApps.bat" %1 > "!LOG!" 2>&1
cd /d "%BUNDLE%"
findstr /c:"All five stages passed" "!LOG!" >nul
if errorlevel 1 goto :one_failed
set /a PASS+=1
echo   lesson %1: all five stages passed
goto :eof
:one_failed
echo   lesson %1: FAILED - RunApps said:
type "!LOG!"
echo.
goto :eof

REM %1 one app, 56a: the finished app's Source\ (reference_apps\56a\Source, written from the step-marked answer by
REM tools\make_reference_apps.py) laid into the scratch course's Apps\56a\Source, beside the course's own README.md
REM and expected.spec, then RunApps on it.
:app
set /a TOTAL+=1
set "ID=%~1"
if not exist "%BUNDLE%reference_apps\!ID!\Source\" (echo   app !ID!: no reference app & goto :eof)
if not exist "%SCRATCH%\Apps\!ID!\" (echo   app !ID!: the course has no Apps\!ID! & goto :eof)
if exist "%SCRATCH%\Apps\!ID!\Source" rmdir /s /q "%SCRATCH%\Apps\!ID!\Source"
xcopy /y /q /e /i "%BUNDLE%reference_apps\!ID!\Source\*" "%SCRATCH%\Apps\!ID!\Source\" >nul
set "LOG=%TEMP%\frg_refapp_!ID!.txt"
call "%SCRATCH%\RunApps.bat" !ID! > "!LOG!" 2>&1
cd /d "%BUNDLE%"
findstr /c:"All five stages passed" "!LOG!" >nul
if errorlevel 1 goto :app_failed
set /a PASS+=1
echo   app !ID!: all five stages passed
goto :eof
:app_failed
echo   app !ID!: FAILED - RunApps said:
type "!LOG!"
echo.
goto :eof

:exerciser
REM The engine exerciser: every part of the object layer, built the way RunApps.bat builds an app.
if not exist "%BUNDLE%reference_apps\exerciser\main.cpp" goto :eof
set /a TOTAL+=1
call "%SCRATCH%\frg\FindCompiler.bat" > "%TEMP%\frg_refapp_ex_find.txt" 2>&1
cd /d "%SCRATCH%"
if not "%FRG_COMPILER_FOUND%"=="1" goto :exerciser_no_compiler
set "EXDEF="
set "EXLIB="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Include\shaderc\shaderc.hpp" if exist "%VULKAN_SDK%\Lib\shaderc_shared.lib" set "EXDEF=/DFRG_HAS_SHADERC=1"
if defined EXDEF set "EXLIB=shaderc_shared.lib"
if defined EXDEF set "PATH=%VULKAN_SDK%\Bin;%PATH%"
cl /nologo /std:c++20 /EHsc /Zi %EXDEF% /I frg\include /I frg\third_party /I"%VULKAN_SDK%\Include" "%BUNDLE%reference_apps\exerciser\main.cpp" frg\src\Reference\*.cpp /Fe:exerciser.exe /link /LIBPATH:"%VULKAN_SDK%\Lib" vulkan-1.lib %EXLIB% > "%TEMP%\frg_refapp_ex_build.txt" 2>&1
if errorlevel 1 goto :exerciser_build_failed
"%SCRATCH%\exerciser.exe" > "%TEMP%\frg_refapp_ex_run.txt" 2>&1
if errorlevel 1 goto :exerciser_failed
set /a PASS+=1
echo   the exerciser: all areas passed
REM Every area, so a report shows what ran and what was skipped.
findstr /c:" PASS" /c:" SKIPPED" "%TEMP%\frg_refapp_ex_run.txt"
goto :eof
:exerciser_no_compiler
echo   the exerciser: FAILED - no compiler found
goto :eof
:exerciser_build_failed
echo   the exerciser: FAILED to build - the compiler said:
findstr /i "error" "%TEMP%\frg_refapp_ex_build.txt"
goto :eof
:exerciser_failed
echo   the exerciser: FAILED - it said:
findstr /v /c:" INFO " /c:" DEBUG " "%TEMP%\frg_refapp_ex_run.txt"
goto :eof

:suite
REM This machine has a GPU: a skipped test is a failure of this check, not a pass.
set /a TOTAL+=1
set "SLOG=%TEMP%\frg_refapp_suite.txt"
set "SLINE="
pushd "%SCRATCH%\frg"
call "%SCRATCH%\frg\TestEngine.bat" 151 upto > "!SLOG!" 2>&1
set SRC=!errorlevel!
popd
for /f "delims=" %%L in ('findstr /c:" passing" "!SLOG!"') do set "SLINE=%%L"
if not "!SRC!"=="0" goto :suite_failed
findstr /c:"skipped: no Vulkan device" "!SLOG!" >nul
if not errorlevel 1 goto :suite_failed
set /a PASS+=1
echo   TestEngine, every lesson on this GPU: passed -!SLINE!
goto :eof
:suite_failed
echo   TestEngine, every lesson on this GPU: FAILED -!SLINE!
findstr /c:"FAILED" /c:"CRASHED" /c:"skipped: no Vulkan device" "!SLOG!"
echo   the full log: !SLOG!
goto :eof

:fault
REM TestEngine's crash report and sanitize mode: the reference engine with a fault switched on through MSVC's CL variable.
REM %1 the check's name, %2 the define, %3 TestEngine's arguments, %4 the text the output must show, or "clean".
set /a TOTAL+=1
set "FLOG=%TEMP%\frg_refapp_fault_!TOTAL!.txt"
set "CL=%~2"
pushd "%SCRATCH%\frg"
call "%SCRATCH%\frg\TestEngine.bat" %~3 > "!FLOG!" 2>&1
set FRC=!errorlevel!
popd
set "CL="
if /I "%~4"=="clean" goto :fault_clean
findstr /c:"%~4" "!FLOG!" >nul
if errorlevel 1 goto :fault_failed
set /a PASS+=1
echo   TestEngine, %~1: passed
goto :eof
:fault_clean
if not "!FRC!"=="0" goto :fault_failed
REM A report's own line, never the bare word: sanitize mode's banner says "building with AddressSanitizer".
findstr /c:"ERROR: AddressSanitizer" /c:"runtime error:" "!FLOG!" >nul
if not errorlevel 1 goto :fault_failed
set /a PASS+=1
echo   TestEngine, %~1: passed
goto :eof
:fault_failed
echo   TestEngine, %~1: FAILED - it said:
type "!FLOG!"
goto :eof

:usage
echo   usage: VerifyReferenceApps.bat ^<course folder^> [lesson or app ...]
exit /b 2
:no_course
echo   No RunApps.bat in "%COURSE%": give the course folder, the one that holds RunApps.bat.
exit /b 2
:copy_failed
echo   Could not copy the course to %SCRATCH% (robocopy exit code %RC%; 8 or more is a failure).
exit /b 2
