@echo off
setlocal enabledelayedexpansion
REM TestEngine.bat - build the tests and run one lesson's suite.
REM   TestEngine.bat            every lesson
REM   TestEngine.bat 1          lesson 1 only
REM   TestEngine.bat 1 upto     lesson 1 and everything before it
REM   TestEngine.bat 1 verbose  full doctest output, file and line detail
REM   TestEngine.bat 1 sanitize built with AddressSanitizer: an out-of-bounds
REM                           write names the line that did it
REM   TestEngine.bat list       which lessons have tests
cd /d "%~dp0"
REM "01" and "1" name the same lesson: drop leading zeros first, or 01 pads to 001 and finds no suite
REM (and "01 upto" runs every lesson). The goto keeps the exit code for a cmd /c caller.
echo %~1| findstr /R /X "0[0-9][0-9]*" >nul
if errorlevel 1 goto :lesson_number_ok
for /f "tokens=* delims=0" %%a in ("%~1") do set "NOZERO=%%a"
if not defined NOZERO set "NOZERO=0"
call "%~f0" !NOZERO! %2 %3
exit /b !errorlevel!
:lesson_number_ok
REM Lessons and test sources are discovered from the files present, never listed by hand:
REM a hand-written list once stopped at lesson 94 and left eight later lessons untested.
REM cmd has no [0-9] wildcard and no regex capture: try three digits after "Test", then two
REM (lessons reach 100). Mark each lesson found, then list them by counting, so the order is
REM numeric: a directory listing puts Test100 before Test10.
set LESSONS=
for %%F in (tests\Test*.cpp) do (
    set "TNAME=%%~nF"
    set "TNUM="
    set "T3=!TNAME:~4,3!"
    echo !T3!| findstr /R "^[0-9][0-9][0-9]$" >nul && set "TNUM=!T3!"
    if not defined TNUM (
        set "T2=!TNAME:~4,2!"
        echo !T2!| findstr /R "^[0-9][0-9]$" >nul && set "TNUM=!T2!"
    )
    if defined TNUM set "HAS_!TNUM!=1"
)
for /L %%N in (1,1,199) do (
    set "PN=%%N"
    if %%N LSS 10 set "PN=0%%N"
    if defined HAS_!PN! set "LESSONS=!LESSONS! !PN!"
)
if defined LESSONS set "LESSONS=!LESSONS:~1!"
set "ENGINE_LESSONS=!LESSONS!"

if /I "%~1"=="list" (
    echo Engine lessons:       %ENGINE_LESSONS%
    echo Tests written so far: %LESSONS%
    exit /b 0
)

REM A lesson with no tests yet should say so, not report someone else's failures.
if not "%~1"=="" if /I not "%~1"=="verbose" if /I not "%~1"=="bonus" if /I not "%~2"=="upto" (
    set N=%~1
    REM  "1abc" LSS 110 is a string comparison in cmd and happens to be true,
    REM  so a non-numeric argument used to be padded and reported as a shader
    REM  lesson. Reject anything with a non-digit first, and say what was
    REM  actually wrong.
    echo !N!| findstr /R "^[0-9][0-9]*$" >nul
    if errorlevel 1 (
        echo.
        echo   "!N!" is not a lesson number.
        echo.
        echo   Usage:  TestEngine.bat 11          one lesson
        echo           TestEngine.bat 11 upto     that lesson and everything before it
        echo           TestEngine.bat list        which lessons have tests
        echo           TestEngine.bat bonus       the optional harder problems
        echo.
        goto :exit2
    )
    if 1!N! LSS 110 (set PAD=0!N!) else (set PAD=!N!)
    set HAS=no
    for %%L in (%LESSONS%) do if "%%L"=="!PAD!" set HAS=yes
    set ISENG=no
    for %%L in (%ENGINE_LESSONS%) do if "%%L"=="!PAD!" set ISENG=yes
    if "!HAS!"=="no" (
        echo.
        set "LPAGE="
        for %%P in ("..\lessons\!PAD!-*.html") do set "LPAGE=%%P"
        set "LTEST="
        for /d %%T in ("..\testing\!PAD!-*") do set "LTEST=%%T"
        if defined LTEST (
            echo   Lesson !PAD! is a testing lesson: you write its tests, and the judge checks them.
            echo   Check it from the course folder with:  JudgeTests.bat !PAD!
        ) else if not defined LPAGE (
            echo   Lesson !PAD! is not written yet.
        ) else if exist "..\Apps\!PAD!a\README.md" (
            echo   Lesson !PAD! is an app lesson, with no engine tests.
            echo   Check it from the course folder with:  RunApps.bat !PAD!
        ) else (
            echo   Lesson !PAD! is a shader lesson, with no engine tests.
            echo   Check it from the course folder with:  shadertool.bat --file yours.frag --check shader-specs\lesson!PAD!.spec
        )
        echo   Tests exist for: %LESSONS%
        echo.
        goto :exit2
    )
)
REM The tests of the lessons up to the one asked for, and no further: lesson 01 needs lesson 01's
REM functions, not the whole engine's. With no lesson named, every lesson; the harder problems only
REM in bonus mode. Lesson numbers are compared as 1 and three digits - 1005, 1100 - because cmd
REM reads a leading 0 as octal, and 08 and 09 are not octal numbers.
set "BONUS=no"
set "STUBBED=no"
if /I "%~1"=="bonus" set "BONUS=yes"
set "LIM3=999"
set "ASKED=0"
echo %~1| findstr /R "^[0-9][0-9]*$" >nul
if not errorlevel 1 (
    set "LIM3=00%~1"
    set "ASKED=%~1"
)
set "LIM3=!LIM3:~-3!"
set "SRC=tests\TestMain.cpp tests\TestCraft.cpp"
if "!BONUS!"=="yes" set "SRC=!SRC! tests\TestBonus.cpp"
for %%F in (tests\Test*.cpp) do (
    set "TNAME=%%~nF"
    set "TNUM="
    set "T3=!TNAME:~4,3!"
    echo !T3!| findstr /R "^[0-9][0-9][0-9]$" >nul && set "TNUM=!T3!"
    if not defined TNUM (
        set "T2=!TNAME:~4,2!"
        echo !T2!| findstr /R "^[0-9][0-9]$" >nul && set "TNUM=0!T2!"
    )
    if defined TNUM if 1!TNUM! LEQ 1!LIM3! set "SRC=!SRC! %%F"
)
REM Your implementations, one folder per module (src\Core\Log.cpp), and any file left in src\ itself.
for %%F in (src\*.cpp) do set "SRC=!SRC! %%F"
for /d %%D in (src\*) do for %%F in (%%D\*.cpp) do set "SRC=!SRC! %%F"

if not exist build mkdir build

call "%~dp0FindCompiler.bat"
if "%FRG_COMPILER_FOUND%"=="0" exit /b 1

REM Some headers use Vulkan types, so the SDK's include directory is needed.
REM The SDK installer sets VULKAN_SDK; a Developer Command Prompt does not.
set FRG_VK_INC=
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Include\vulkan\vulkan.h" set "FRG_VK_INC=%VULKAN_SDK%\Include"
if not defined FRG_VK_INC if defined VULKAN_SDK if exist "%VULKAN_SDK%\include\vulkan\vulkan.h" set "FRG_VK_INC=%VULKAN_SDK%\include"
if not defined FRG_VK_INC goto :no_vulkan
goto :have_vulkan

:no_vulkan
echo.
echo   Cannot find the Vulkan headers.
echo.
if defined VULKAN_SDK echo   VULKAN_SDK is set to: %VULKAN_SDK%
if defined VULKAN_SDK echo   but there is no Include\vulkan\vulkan.h under it.
if not defined VULKAN_SDK echo   VULKAN_SDK is not set in this shell.
echo.
echo   If you have just installed the SDK, open a NEW terminal: environment
echo   variables set by an installer do not reach shells already running.
echo.
echo   If it is installed and VULKAN_SDK is still unset, point at it by hand:
echo     set VULKAN_SDK=C:\VulkanSDK\1.4.357.0
echo.
exit /b 1

:have_vulkan

REM Runtime GLSL compilation (Lesson 21) uses shaderc, which the Vulkan SDK ships. With cl, the SDK's
REM shaderc_shared.lib is linked and FRG_HAS_SHADERC defined; its DLL is in the SDK's Bin folder.
REM vulkan-1.lib is always linked: your engine calls Vulkan from Lesson 05 on. Without it every vkXxx function would be
REM reported below as one of yours not implemented yet (found 28 September, when the tests first linked the whole reference engine).
set "SHADERC_DEF="
set "SHADERC_LIB="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Include\shaderc\shaderc.hpp" if exist "%VULKAN_SDK%\Lib\shaderc_shared.lib" (
    set "SHADERC_DEF=/DFRG_HAS_SHADERC=1"
    set "SHADERC_LIB="%VULKAN_SDK%\Lib\shaderc_shared.lib""
    set "PATH=%VULKAN_SDK%\Bin;%PATH%"
)

echo building with %FRG_CXX%...
if /I "%FRG_CXX%"=="cl" (
    REM MSVC has AddressSanitizer but not UBSan. Needs Visual Studio 2019 16.9 or later.
    set SANFLAGS=
    if /I "%~2"=="sanitize" set SANFLAGS=/fsanitize=address
    if defined SANFLAGS echo   building with AddressSanitizer ^(slower, and far more specific^)
    REM /bigobj: with AddressSanitizer a whole engine in one file passes the object format's section limit, error C1128.
    REM /W3: the warning level FixIt.bat and JudgeTests.bat use; a higher one was not measured with MSVC.
    REM No warnings from third_party (/external:W0); none for getenv or freopen,
    REM where MSVC advises _dupenv_s and freopen_s, not standard C++; and no C5046 for a template function not written yet,
    REM which the list of missing functions already names. Measured with VS 2026 on 3 December 2026.
    cl /nologo /std:c++20 /EHsc /Zi /W3 /bigobj /D_CRT_SECURE_NO_WARNINGS /wd5046 /external:I third_party /external:W0 !SANFLAGS! !SHADERC_DEF! /I include /I third_party /I tests /I "%FRG_VK_INC%" %SRC% /Fe:build\FrgTests.exe /Fo:build\ /Fd:build\ /link /LIBPATH:"%VULKAN_SDK%\Lib" vulkan-1.lib !SHADERC_LIB! > build\build.log 2>&1
)
if errorlevel 1 (
    findstr /C:"unresolved external" build\build.log >nul
    if !errorlevel!==0 (
        REM tools\MissingReport.cpp turns the linker's list into the earliest unfinished lesson's
        REM functions, grouped by the file each one is written in. It is built once, and again only
        REM when its source changes; it uses the standard library only, so it builds before the engine.
        fc /b tools\MissingReport.cpp build\MissingReport.src >nul 2>&1
        if errorlevel 1 call :build_missing_report
        if not exist build\MissingReport.exe (
            echo.
            echo Not implemented yet - and the helper that sorts the list did not build:
            type build\missing.log
            goto :exit1
        )
        REM With a lesson asked for and MSVC, the tests run anyway: each missing function is linked to a stand-in
        REM through MissingReport --stubs and /ALTERNATENAME, and each test runs on its own, so the ones that need
        REM nothing missing pass and the others say which function they wait for.
        set "STUBS="
        if /I "%FRG_CXX%"=="cl" if not "!ASKED!"=="0" set "STUBS=--stubs build"
        if /I "%FRG_CXX%"=="cl" if "!BONUS!"=="yes" set "STUBS=--stubs build"
        if exist build\MissingStubs.cpp del build\MissingStubs.cpp
        if exist build\MissingStubs.rsp del build\MissingStubs.rsp
        build\MissingReport.exe build\build.log include !ASKED! TestEngine.bat !STUBS! > build\missing.txt
        if not exist build\MissingStubs.cpp (
            type build\missing.txt
            goto :exit1
        )
        set "OBJS="
        for %%F in (%SRC%) do set "OBJS=!OBJS! build\%%~nF.obj"
        cl /nologo /std:c++20 /EHsc !SANFLAGS! /c build\MissingStubs.cpp /Fo:build\MissingStubs.obj > build\stubs.log 2>&1
        if errorlevel 1 (
            type build\missing.txt
            goto :exit1
        )
        REM link itself, not cl /link: after /link, cl leaves @build\MissingStubs.rsp unopened, as link does with an
        REM @file named inside another response file (LNK1181). Measured with VS 2026 on 3 December 2026.
        link /nologo /DEBUG !OBJS! build\MissingStubs.obj /OUT:build\FrgTests.exe /LIBPATH:"%VULKAN_SDK%\Lib" vulkan-1.lib !SHADERC_LIB! @build\MissingStubs.rsp >> build\stubs.log 2>&1
        if errorlevel 1 (
            type build\missing.txt
            goto :exit1
        )
        set "STUBBED=yes"
        goto :built
    )
    echo.
    echo BUILD FAILED
    findstr /C:"error" build\build.log
    echo.
    echo   Full output in build\build.log
    exit /b 1
)
:built
call :show_warnings build\build.log

set REPORTER=-r=plain
if /I "%~1"=="verbose" set REPORTER=
if /I "%~2"=="verbose" set REPORTER=

REM The test framework exits 0 when everything passes and 1 when a test fails.
REM Any other code means the process crashed, and :run_tests says so.
set MODE=%~2
set LESSON_ARG=%~1
if "!BONUS!"=="yes" ( call :run_tests !REPORTER! -ts=bonus & exit /b !errorlevel! )
if "%~1"=="" ( call :run_tests !REPORTER! & exit /b !errorlevel! )
if /I "%~1"=="verbose" ( call :run_tests & exit /b !errorlevel! )

set N=%~1
if 1%N% LSS 110 (set PAD=0%N%) else (set PAD=%N%)

if /I "%~2"=="upto" (
    set FILTER=
    for %%L in (%LESSONS%) do (
        if 1%%L LEQ 1!PAD! ( if "!FILTER!"=="" (set FILTER=L%%L) else (set FILTER=!FILTER!,L%%L) )
    )
    call :run_tests !REPORTER! -ts=!FILTER!
    exit /b !errorlevel!
)
call :run_tests !REPORTER! -ts=L!PAD!
exit /b !errorlevel!

REM The blocks above leave through these labels. An exit /b inside a ( ) block with more lines after it reaches a
REM cmd /c caller, and VS Code's task, as exit code 0.
:exit1
exit /b 1
:exit2
exit /b 2

REM ---------------------------------------------------------------------------
REM Run the tests and read how they ended. A crash is not a failure: it usually
REM means an out-of-bounds write, and the crash came later, somewhere unrelated.
REM ---------------------------------------------------------------------------
:run_tests
if "!STUBBED!"=="yes" (
    REM Some functions are still missing: every test runs on its own, see the build step, then the list of what to write.
    build\FrgTests.exe %* --frg-isolate
    set RC=!errorlevel!
    type build\missing.txt
    exit /b !RC!
)
build\FrgTests.exe %*
set RC=!errorlevel!
if !RC! NEQ 0 if !RC! NEQ 1 (
    echo.
    echo   The tests did not fail: they crashed ^(exit code !RC!^).
    echo   That usually means your code wrote or read out of bounds, and the
    echo   crash came later, somewhere unrelated to the mistake.
    if /I not "%MODE%"=="sanitize" (
        echo   Run the same lesson under AddressSanitizer to find the line:
        echo.
        echo       TestEngine.bat %LESSON_ARG% sanitize
    )
    echo.
)
exit /b !RC!

REM show_warnings <log>: warnings are shown even when the build succeeds. C4506 (no definition for an inline function)
REM is left out: it means a body not written yet, which the list of missing functions already says. The lines are printed by findstr itself: a warning's text may hold < > ! which echo would break.
:show_warnings
findstr /I /R /C:"warning C[0-9]" /C:"warning:" "%~1" 2>nul | findstr /I /V /C:"C4506" > "%~1.warnings" 2>nul
set "NWARN=0"
REM find.exe by its full path (Git's find, first on PATH in Git Bash, searches the whole drive); unquoted: for /f's
REM cmd /c drops a command's first and last quote. %SystemRoot% holds no space.
for /f %%n in ('%SystemRoot%\System32\find.exe /c /v "" ^< "%~1.warnings"') do set "NWARN=%%n"
if "!NWARN!"=="0" exit /b 0
echo   !NWARN! compiler warning(s), in the order the compiler wrote them; up to five of them:
findstr /N "." "%~1.warnings" | findstr /B /R "^[1-5]:"
echo   All of them in %~1
exit /b 0

REM ---------------------------------------------------------------------------
REM Build tools\MissingReport.cpp with cl, and keep a copy of the source
REM it was built from, so the next run rebuilds only if the source has changed.
REM ---------------------------------------------------------------------------
:build_missing_report
if exist build\MissingReport.exe del build\MissingReport.exe
cl /nologo /std:c++20 /EHsc /O1 tools\MissingReport.cpp /Fe:build\MissingReport.exe /Fo:build\MissingReport.obj > build\missing.log 2>&1
if exist build\MissingReport.exe copy /y tools\MissingReport.cpp build\MissingReport.src >nul
exit /b 0
