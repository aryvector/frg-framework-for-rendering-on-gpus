@echo off
setlocal enabledelayedexpansion
REM ---------------------------------------------------------------------------
REM  FixIt.bat - build and judge one fixit: broken code to fix, a test to write,
REM  something to build, or a measurement to judge.
REM
REM    FixIt.bat 11a        one fixit, whose folder is fixit\11a-*
REM    FixIt.bat list       every fixit, with its kind and title
REM    FixIt.bat 02a --verbose   a shader fixit, naming the checks that pass as well
REM    FixIt.bat 11a --fresh     take the course's version again; yours moves to fixit\.old\
REM
REM  You work in your own copy, fixit\11a-*; the course keeps its version in originals\fixit\11a-*, which a git pull
REM  updates. The first run makes your copy, and a later one tells you if the course has changed the fixit since
REM  (tools\course\MyCopies.ps1 does both).
REM
REM  Each fixit folder has a fixit.txt saying what it is: title, kind - debug,
REM  test, build, judge or tests (their tests, judged by JudgeTests) - engine: none or the lessons it builds on, and
REM  vulkan: yes or no, whether the fixit's own C++ links Vulkan (a shader fixit builds no C++ and says no: it runs
REM  through shadertool, which always uses your GPU). Three stages, reported separately: build, run, judge.
REM  Builds with MSVC, as RunApps.bat does: FindCompiler.bat finds it.
REM ---------------------------------------------------------------------------
cd /d "%~dp0"

if /I "%~1"=="list" (
    for /d %%D in (originals\fixit\*) do (
        if exist "%%D\fixit.txt" (
            call :field "%%D" kind K
            call :field "%%D" title T
            for /f "delims=-" %%i in ("%%~nxD") do set "N=%%i    "
            echo   !N:~0,4!   !K!    !T!
        )
    )
    exit /b 0
)
echo %~1| findstr /R /X "[0-9][0-9]*[a-z]" >nul
if errorlevel 1 (
    echo.
    echo   Usage:  FixIt.bat 11a     build and judge one fixit
    echo           FixIt.bat list    every fixit
    echo.
    exit /b 2
)
set "ID=%~1"
if "!ID:~2,1!"=="" set "ID=0!ID!"
set "NAME="
set COUNT=0
for /d %%D in (originals\fixit\%ID%-*) do (
    set "NAME=%%~nxD"
    set /a COUNT+=1
)
if not "!COUNT!"=="1" (
    echo.
    echo   There is no fixit !ID!. FixIt.bat list shows them all.
    echo.
    exit /b 2
)
set "FRESH="
set "VERBOSE="
for %%A in (%2 %3) do (
    if /I "%%~A"=="--fresh" set "FRESH=-Fresh"
    if /I "%%~A"=="--verbose" set "VERBOSE=--verbose"
)
REM Your copy, fixit\NAME: made now if it is not there yet, brought up to date if the course changed it and you did not.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\course\MyCopies.ps1" fixit "!NAME!" !FRESH!
if errorlevel 1 exit /b 1
set "DIR=fixit\!NAME!"
call :field "!DIR!" kind KIND
call :field "!DIR!" engine ENGINE
call :field "!DIR!" vulkan VULKAN
call :field "!DIR!" title TITLE
echo Fixit !ID! - !TITLE!
echo.

REM A fixit built on your engine is only fair if your engine is right: otherwise the bug you hunt might be in your
REM own lesson, not in the fixit. TestEngine records each lesson's last result; each one named must have passed.
set "PROGRESS=progress"
if defined FRG_PROGRESS_DIR set "PROGRESS=%FRG_PROGRESS_DIR%"
set "ENGINE_SRC="
set "USES_ENGINE=yes"
if "!ENGINE!"=="" set "USES_ENGINE=no"
if /I "!ENGINE!"=="none" set "USES_ENGINE=no"
if "!USES_ENGINE!"=="yes" (
    for %%L in (!ENGINE!) do (
        set "P=0%%L"
        set "P=!P:~-2!"
        if %%L GEQ 100 set "P=%%L"
        findstr /R /C:"status.:.pass" "!PROGRESS!\results\engine-!P!.json" >nul 2>&1
        if errorlevel 1 (
            echo   This fixit builds on your Lesson !P!, which has not passed yet.
            echo   Run  frg\TestEngine.bat %%L  until it passes, then come back: otherwise the bug you
            echo   find might be in your engine, not in the fixit.
            echo.
            exit /b 2
        )
    )
    REM Your engine, as EngineEnv.bat lists it for every script that builds it.
    call frg\EngineEnv.bat
    set "ENGINE_SRC=!FRG_ENGINE_SRC!"
)
REM A fixit of their tests is judged as a testing lesson is: the correct code and the planted bugs, in every world.
if /I "!KIND!"=="tests" (
    call "%~dp0JudgeTests.bat" "!DIR!"
    exit /b !errorlevel!
)
REM Your engine calls Vulkan from Lesson 05 on, so a fixit built on it links Vulkan whatever its own code needs.
if defined ENGINE_SRC set "VULKAN=yes"

REM A shader fixit (fixit.txt names "shader:", and optionally "vert:") is checked by shadertool against the fixit's own
REM fixit.spec, exactly as a shader lesson is: nothing to build, and PASS when every check passes.
call :field "!DIR!" shader SHADER
call :field "!DIR!" vert VERT
if not "!SHADER!"=="" goto :kind_shader

call frg\FindCompiler.bat
if "%FRG_COMPILER_FOUND%"=="0" exit /b 1
set "VKINC="
set "LINK="
if /I "!VULKAN!"=="yes" (
    call frg\EngineEnv.bat vulkan
    if errorlevel 1 goto :no_vulkan
    set "VKINC=/I"!FRG_VK_INC!""
    set "SHADERC_LIB="
    if defined VULKAN_SDK if exist "%VULKAN_SDK%\Lib\shaderc_shared.lib" set "SHADERC_LIB=shaderc_shared.lib"
    if defined VULKAN_SDK set "PATH=%VULKAN_SDK%\Bin;%PATH%"
    set "LINK=/link /LIBPATH:"%VULKAN_SDK%\Lib" vulkan-1.lib !SHADERC_LIB!"
)
set "SHADERC_DEF="
if /I "!VULKAN!"=="yes" if defined VULKAN_SDK if exist "%VULKAN_SDK%\Include\shaderc\shaderc.hpp" set "SHADERC_DEF=/DFRG_HAS_SHADERC=1"
if not exist "!DIR!\build" mkdir "!DIR!\build"

if /I "!KIND!"=="test" goto :kind_test
if /I "!KIND!"=="debug" goto :kind_run
if /I "!KIND!"=="build" goto :kind_run
if /I "!KIND!"=="judge" goto :kind_run
echo   !DIR!\fixit.txt does not say a kind this script knows: debug, test, build or judge.
echo.
exit /b 2

:kind_shader
if not exist "!DIR!\build" mkdir "!DIR!\build"
echo [1/2] checking !SHADER! with shadertool
echo.
set "ROOT=%CD%"
set "VARG="
if not "!VERT!"=="" set "VARG=--vert "!ROOT!\!DIR!\!VERT!""
if defined VERBOSE set "VARG=!VARG! --verbose"
pushd "!DIR!\build"
REM A fixit is practice: its run must not stand as the lesson's own shadertool result in progress\.
set "FRG_NO_RECORD=1"
call "!ROOT!\shadertool.bat" --file "!ROOT!\!DIR!\!SHADER!" !VARG! --check "!ROOT!\!DIR!\fixit.spec" > check.log 2>&1
set RC=!errorlevel!
popd
findstr /V /C:"[shadertool] wrote" "!DIR!\build\check.log"
if exist "!DIR!\build\.frg_check.png" (
    move /Y "!DIR!\build\.frg_check.png" "!DIR!\build\picture.png" >nul
    echo.
    echo   The picture the checks read: !DIR!\build\picture.png
)
echo.
echo [2/2] judging
if "!RC!"=="0" (
    echo   PASS
    echo.
    exit /b 0
)
echo   Not yet. Read the checks above against the shader, then try again.
echo.
exit /b 1

:kind_run
echo [1/3] building
call :build "!DIR!\build\fixit" "" !DIR!\*.cpp
if errorlevel 1 exit /b 1
echo [2/3] running
echo.
call :run "!DIR!\build\fixit"
set RC=!errorlevel!
echo.
echo [3/3] judging
call :crashed !RC!
if not errorlevel 1 exit /b 1
if /I "!KIND!"=="judge" (
    echo   Those are the measurements. Decide, and write why in NOTEBOOK\fixit-!ID!.md.
    echo   Then open "My take" on the page and compare.
    echo.
    exit /b 0
)
if "!RC!"=="0" (
    findstr /X /C:"PASS" "!DIR!\build\fixit.run.log" >nul
    if not errorlevel 1 (
        echo   PASS
        echo.
        exit /b 0
    )
)
echo   Not yet. Read the output above against the code, then try again.
echo.
exit /b 1

:kind_test
REM Your test, MyTest.cpp, with the code's own tests, against their version in theirs\ and against yours in yours\.
echo [1/3] building, twice: against their code and against yours
set "TS="
if exist "!DIR!\theirs\*.cpp" set "TS=!DIR!\theirs\*.cpp"
set "YS="
if exist "!DIR!\yours\*.cpp" set "YS=!DIR!\yours\*.cpp"
call :build "!DIR!\build\theirs" "!DIR!\theirs" !DIR!\*.cpp !TS!
if errorlevel 1 exit /b 1
call :build "!DIR!\build\yours" "!DIR!\yours" !DIR!\*.cpp !YS!
if errorlevel 1 exit /b 1
echo [2/3] running
echo.
echo on their code:
call :run "!DIR!\build\theirs"
set A=!errorlevel!
echo on yours:
call :run "!DIR!\build\yours"
set B=!errorlevel!
echo.
echo [3/3] judging
call :crashed !A!
if not errorlevel 1 exit /b 1
call :crashed !B!
if not errorlevel 1 exit /b 1
set "CAUGHT=no"
if not "!A!"=="0" if "!B!"=="0" set "CAUGHT=yes"
if "!CAUGHT!"=="yes" (
    echo   PASS: your test catches their bug.
    echo.
    exit /b 0
)
if "!A!"=="0" echo   Not yet: every test passes on their code, so your test does not catch the bug.
if not "!B!"=="0" echo   Not yet: a test fails on yours, so it checks something your code is right not to do.
echo.
exit /b 1

REM ---------------------------------------------------------------------------
REM :build <exe without .exe> <folder holding UnderTest.hpp, or ""> <sources...>
REM The fixit's sources, your engine's if it builds on it, and QuietCrash.cpp, which keeps a crash from opening a window.
REM ---------------------------------------------------------------------------
:build
set "EXE=%~1"
set "UNDER="
if not "%~2"=="" set "UNDER=/I "%~2""
set "SOURCES="
:build_args
if "%~3"=="" goto :build_go
set "SOURCES=!SOURCES! %~3"
shift /3
goto :build_args
:build_go
if not exist "!EXE!.obj\" mkdir "!EXE!.obj"
cl /nologo /std:c++20 /EHsc /Zi /W3 !SHADERC_DEF! !UNDER! /I "!DIR!" /I frg\include /I frg\third_party !VKINC! !SOURCES! !ENGINE_SRC! tools\fixit\QuietCrash.cpp /Fe:"!EXE!.exe" /Fo:"!EXE!.obj\\" /Fd:"!EXE!.obj\\" !LINK! > "!EXE!.log" 2>&1
if errorlevel 1 (
    echo.
    echo   It did not build:
    findstr /C:"error" "!EXE!.log"
    echo.
    echo   Full output in !EXE!.log
    echo.
    exit /b 1
)
exit /b 0

REM :run <exe without .exe> - runs it, keeps its output beside it, prints it, and returns its exit code
:run
"%~1.exe" > "%~1.run.log" 2>&1
set RRC=!errorlevel!
type "%~1.run.log"
exit /b !RRC!

REM EngineEnv.bat has said what is missing. Left through a label: an exit /b inside a ( ) block with more lines after
REM it reaches a cmd /c caller as exit code 0.
:no_vulkan
exit /b 1

REM :crashed <exit code> - errorlevel 0 if it was a crash, and says so; 1 otherwise
:crashed
if %~1 LSS 0 (
    echo.
    echo   The program did not fail: it crashed ^(exit code %~1, an exception such as an access violation^).
    echo.
    exit /b 0
)
exit /b 1

REM :field <folder> <name> <variable> - the value of "name:" in the folder's fixit.txt, without leading spaces
:field
set "FIELD="
for /f "usebackq tokens=1,* delims=:" %%a in ("%~1\fixit.txt") do (
    if /I "%%a"=="%~2" set "FIELD=%%b"
)
:field_trim
if "!FIELD:~0,1!"==" " (
    set "FIELD=!FIELD:~1!"
    goto :field_trim
)
set "%~3=!FIELD!"
exit /b 0
