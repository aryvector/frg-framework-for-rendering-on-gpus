@echo off
REM ---------------------------------------------------------------------------
REM  RunApps.bat - build and check an app lesson's apps (Apps\NNa and Apps\NNb).
REM
REM  Five stages, reported separately, because "it does not work" is several
REM  different problems and you want to know which:
REM
REM    1  the framework builds   your frg\src compiles
REM    2  the app builds         Apps\NNx\Source\*.cpp links against it
REM    3  the shaders are right  method checks on the compiled SPIR-V (if the
REM                              assignment has any)
REM    4  the app runs           exit code 0, a capture, no validation error
REM    5  the picture is right   the checks in Apps\NNx\expected.spec
REM
REM  Usage:  RunApps.bat 56a    one app
REM          RunApps.bat 56     both of lesson 56's apps, a then b
REM          RunApps.bat list   which apps there are
REM          RunApps.bat 56a window    the same, built with GLFW and run in a window
REM          RunApps.bat project NAME [window]   one of your own projects, Projects\NAME: what
REM                                  RunProject.bat runs (stages 1, 2 and 4; a project has no
REM                                  checks, and nothing is recorded)
REM
REM  The run writes into Apps\NNx\Output\RunApps (its own folder, so a run of
REM  yours with your own options, in Apps\NNx\Output, is left alone).
REM
REM  Two things cmd itself decides: the framework is compiled whole on every
REM  run (cmd cannot compare file times), and a hung app is not stopped after a time limit (cmd cannot kill
REM  a process after a deadline): if stage 4 sits there, press Ctrl-C. A hang
REM  there is usually a fence or semaphore that is never signalled.
REM  A window (--window) needs GLFW. Without the word window the apps are built
REM  without it and run offscreen, as every check runs them. With it, GLFW is
REM  compiled once from shadertool\third_party\glfw into Apps\.frg\glfw, the
REM  framework and the app are built with it, and stage 4 runs the app with
REM  --window: a window opens for the frames the run draws, then closes.
REM ---------------------------------------------------------------------------
setlocal enabledelayedexpansion
cd /d "%~dp0"
if /I "%~1"=="project" goto :project

REM Every app folder, in lesson order: Apps\56a, Apps\56b, Apps\57a, ...
set "APPS="
for /l %%N in (1,1,199) do (
    set "P=%%N"
    if %%N LSS 10 set "P=0%%N"
    for %%X in (a b) do if exist "Apps\!P!%%X\" set "APPS=!APPS! !P!%%X"
)
if not defined APPS set "APPS= none yet"

if /I "%~1"=="list" (
    echo Apps:!APPS!
    exit /b 0
)

set "ST1=[1/5]"
set "ST2=[2/5]"
set "ST4=[4/5]"
REM The second word: nothing, or window (built with GLFW, run with --window).
set "WINDOW="
if /I "%~2"=="window" set "WINDOW=--window"
if not "%~2"=="" if not defined WINDOW goto :usage

REM The argument is digits, then a or b or nothing: with the digits taken out, what is left is "", "a" or "b", and
REM a letter is the last character. The # in front keeps LETTER set while the digits go: replacing text in a
REM variable that is not set is not something to count on.
set "ARG=%~1"
if not defined ARG goto :usage
set "LETTER=#!ARG!"
set "LETTER=!LETTER:0=!"
set "LETTER=!LETTER:1=!"
set "LETTER=!LETTER:2=!"
set "LETTER=!LETTER:3=!"
set "LETTER=!LETTER:4=!"
set "LETTER=!LETTER:5=!"
set "LETTER=!LETTER:6=!"
set "LETTER=!LETTER:7=!"
set "LETTER=!LETTER:8=!"
set "LETTER=!LETTER:9=!"
set "LETTER=!LETTER:~1!"
if "!LETTER!"=="!ARG!" goto :usage
if defined LETTER (
    if not "!LETTER!"=="a" if not "!LETTER!"=="b" goto :usage
    if not "!ARG:~-1!"=="!LETTER!" goto :usage
)
set "NUM=!ARG!"
if defined LETTER set "NUM=!ARG:~0,-1!"

REM The number, without leading zeros, then written with two digits at least: 7 -> 07.
:strip_zero
if "!NUM:~0,1!"=="0" if not "!NUM:~1!"=="" (
    set "NUM=!NUM:~1!"
    goto :strip_zero
)
if "!NUM:~1!"=="" set "NUM=0!NUM!"

if defined LETTER goto :one_app

REM Both apps of a lesson: each in turn, and the result is the worse of the two.
set WORST=0
set FOUND=0
for %%X in (a b) do (
    if exist "Apps\!NUM!%%X\" (
        set FOUND=1
        echo ================================ App !NUM!%%X ================================
        call "%~f0" !NUM!%%X %~2
        if !errorlevel! GTR !WORST! set WORST=!errorlevel!
    )
)
if "!FOUND!"=="0" (
    echo.
    echo   No apps for lesson !NUM!. Apps exist for:!APPS!
    echo.
    exit /b 2
)
exit /b !WORST!

:usage
echo.
echo   Usage:  RunApps.bat 56a     build and check one app
echo           RunApps.bat 56      both of lesson 56's apps
echo           RunApps.bat list    which apps there are
echo           RunApps.bat 56a window   the same, built with GLFW and run in a window
echo.
exit /b 2

REM A project: Projects\NAME, NAME a letter, then letters, digits, _ and -, 40 at most (FRG Hub's rule). The for /f
REM finds a character that is none of those: what is left once they are all taken as separators.
:project
set "ID=%~2"
if not defined ID goto :usage_project
if not "!ID:~40!"=="" goto :usage_project
for /f "delims=abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-" %%X in ("!ID!") do goto :usage_project
for /f "delims=abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ" %%X in ("!ID:~0,1!") do goto :usage_project
set "WINDOW="
if /I "%~3"=="window" set "WINDOW=--window"
if not "%~3"=="" if not defined WINDOW goto :usage_project
set "PROJECT=1"
set "ST1=[1/3]"
set "ST2=[2/3]"
set "ST4=[3/3]"
set "DIR=Projects\!ID!"
if not exist "!DIR!\Source\" (
    echo.
    echo   No project !ID!: there is no Projects\!ID!\Source. FRG Hub's Projects page makes one.
    echo.
    exit /b 2
)
goto :build

:usage_project
echo.
echo   Usage:  RunProject.bat NAME          build your project Projects\NAME and run it
echo           RunProject.bat NAME window   the same, built with GLFW and run in a window until you close it
echo   NAME: a letter, then letters, digits, _ and -, 40 at most.
echo.
exit /b 2

:one_app
set "ID=!NUM!!LETTER!"
set "DIR=Apps\!ID!"
if not exist "!DIR!\" (
    echo.
    echo   No app !ID!. Apps exist for:!APPS!
    echo.
    exit /b 2
)

:build
call frg\FindCompiler.bat
if "%FRG_COMPILER_FOUND%"=="0" exit /b 1

REM Your framework's sources and the Vulkan headers: EngineEnv.bat finds both, for every script that builds the
REM framework, so RunApps builds the same files TestEngine.bat does.
call frg\EngineEnv.bat vulkan
if errorlevel 1 exit /b 1
set "VKINC=!FRG_VK_INC!"
REM Apps load their shaders with shaderc (Lesson 21), which the SDK ships. Its DLL is in the SDK's Bin folder,
REM needed when the app runs.
set "SHADERC_DEF="
set "SHADERC_LIB="
if exist "%VULKAN_SDK%\Include\shaderc\shaderc.hpp" if exist "%VULKAN_SDK%\Lib\shaderc_shared.lib" set "SHADERC_DEF=/DFRG_HAS_SHADERC=1"
if defined SHADERC_DEF set "SHADERC_LIB=shaderc_shared.lib"
if defined SHADERC_DEF set "PATH=%VULKAN_SDK%\Bin;%PATH%"

if not exist "!DIR!\Build" mkdir "!DIR!\Build"

REM --- 1. the framework -----------------------------------------------------------
if defined WINDOW (echo !ST1! building the framework, with GLFW) else echo !ST1! building the framework
set "FRG_SRC=!FRG_ENGINE_SRC!"
if not defined FRG_SRC (
    call :fail "frg\src\ is empty. The app needs the framework you are writing; start with TestEngine.bat."
    exit /b 1
)
REM Its objects are kept apart from any app's: every app links the same ones. Each module's Pch.hpp is beside its
REM .cpp files, and cl looks beside the file that includes it first.
if not exist "Apps\.frg" mkdir "Apps\.frg"
del /q "Apps\.frg\*.obj" >nul 2>&1
set "GLFW_DEF="
set "GLFW_LIB="
if defined WINDOW (
    call :glfw
    if errorlevel 1 exit /b 1
)
if defined WINDOW set "GLFW_DEF=/DFRG_HAS_GLFW=1 /I shadertool\third_party\glfw\include"
if defined WINDOW set GLFW_LIB="Apps\.frg\glfw\glfw3.lib" user32.lib gdi32.lib shell32.lib
REM /W3: the warning level FixIt.bat and JudgeTests.bat use; a higher one was not measured with MSVC. No C4996 for getenv
REM and the like, where MSVC advises _dupenv_s, not standard C++: as TestEngine.bat builds.
cl /nologo /std:c++20 /EHsc /MP /W3 /bigobj /D_CRT_SECURE_NO_WARNINGS /c !SHADERC_DEF! !GLFW_DEF! /I frg\include /I frg\third_party /I "!VKINC!" !FRG_SRC! ^
   /Fo:"Apps\.frg\\" > "!DIR!\Build\framework.log" 2>&1
if errorlevel 1 (
    echo.
    echo   Your framework did not compile. This is not the app's fault.
    findstr /C:"error" "!DIR!\Build\framework.log"
    call :fail "Full output in !DIR!\Build\framework.log"
    exit /b 1
)
call :show_warnings "!DIR!\Build\framework.log"
REM The objects' names go to the linker in a file: a whole framework's list is long for one command line.
(for %%O in (Apps\.frg\*.obj) do echo "%%O")> "Apps\.frg\objects.rsp"

REM --- 2. the app -------------------------------------------------------------
echo !ST2! building the app
set "APP_SRC="
for %%F in ("!DIR!\Source\*.cpp") do set "APP_SRC=!APP_SRC! "%%~fF""
if not defined APP_SRC (
    if defined PROJECT call :fail "!DIR!\Source has no .cpp yet: main.cpp, the app's .hpp and its .cpp."
    if not defined PROJECT call :fail "!DIR!\Source has no .cpp yet. Read !DIR!\README.md for the assignment: main.cpp, the app's .hpp and its .cpp."
    exit /b 1
)
REM The app finds its Source\ (its shaders) through FRG_APP_FOLDER, written with forward slashes: in a C++ string a
REM backslash starts an escape.
set "APP_FOLDER=%~dp0!DIR!"
set "APP_FOLDER=!APP_FOLDER:\=/!"
cl /nologo /std:c++20 /EHsc /Zi /W3 /D_CRT_SECURE_NO_WARNINGS !SHADERC_DEF! /I frg\include /I frg\third_party /I "!VKINC!" ^
   "/DFRG_APP_FOLDER=\"!APP_FOLDER!\"" !APP_SRC! @Apps\.frg\objects.rsp ^
   /Fe:"!DIR!\Build\app.exe" /Fo:"!DIR!\Build\\" /Fd:"!DIR!\Build\\" ^
   /link /LIBPATH:"%VULKAN_SDK%\Lib" vulkan-1.lib !SHADERC_LIB! !GLFW_LIB! > "!DIR!\Build\app.log" 2>&1
if errorlevel 1 (
    echo.
    findstr /C:"unresolved external" "!DIR!\Build\app.log" >nul
    if not errorlevel 1 (
        echo   The link failed. These are declared but not written yet:
        findstr /C:"unresolved external" "!DIR!\Build\app.log"
        echo.
        echo   A framework name belongs to a lesson. TestEngine.bat list shows which
        echo   lessons have tests; TestEngine.bat N names the functions that lesson expects.
    ) else (
        findstr /C:"error" "!DIR!\Build\app.log"
    )
    call :fail "Full output in !DIR!\Build\app.log"
    exit /b 1
)
call :show_warnings "!DIR!\Build\app.log"

REM --- 3. the shaders ---------------------------------------------------------
if defined PROJECT goto :run
set "SPEC=%~dp0!DIR!\expected.spec"
if not exist "!SPEC!" (
    call :fail "!SPEC! is missing. Reinstall the course files for this lesson."
    exit /b 1
)
set "SHADER="
for /f "tokens=1,2" %%A in ('findstr /B /C:"shader " "!DIR!\expected.spec"') do if not defined SHADER set "SHADER=%%B"
if defined SHADER (
    set "SHADER=!SHADER:/=\!"
    echo [3/5] checking the shader !SHADER!
) else (
    echo [3/5] checking the shaders: this assignment has no shader method checks
    goto :run
)
if not exist "!DIR!\Source\!SHADER!" (
    call :fail "The assignment's shader checks are for Source\!SHADER!, and !DIR! has no such file yet."
    exit /b 1
)
REM Absolute paths: shadertool.bat changes directory, so relative ones break inside it.
call "%~dp0shadertool.bat" "%~dp0!DIR!\Source\!SHADER!" --check "!SPEC!" --methods-only > "%~dp0!DIR!\Build\shader.log" 2>&1
if errorlevel 1 (
    type "%~dp0!DIR!\Build\shader.log"
    call :fail "The shader does not yet meet the assignment. The picture is checked later." "%~dp0!DIR!\Build\shader.log"
    exit /b 1
)

REM --- 4. the run -------------------------------------------------------------
:run
if defined WINDOW (echo !ST4! running the app in a window) else echo !ST4! running the app
set "OUTDIR=%~dp0!DIR!\Output\RunApps"
if defined PROJECT set "OUTDIR=%~dp0!DIR!\Output\RunProject"
if exist "!OUTDIR!" rmdir /s /q "!OUTDIR!"
mkdir "!OUTDIR!"
set "OUT=!OUTDIR!\capture.png"
set "ARGS="
if not defined PROJECT for /f "tokens=1,*" %%A in ('findstr /B /C:"args " "!DIR!\expected.spec"') do if not defined ARGS set "ARGS=%%B"
REM A project in a window runs until the window is closed (--frames 0); its first frame is the capture.
if defined PROJECT if defined WINDOW set "ARGS=--frames 0"
REM The framework turns the validation layer's synchronization checks on itself (--sync_validation, on by
REM default), so nothing is set here.
"%~dp0!DIR!\Build\app.exe" --output_folder "!OUTDIR!" --output_image "!OUT!" !ARGS! !WINDOW! > "!DIR!\Build\run.log" 2>&1
set APPRC=!errorlevel!
REM A synchronisation hazard: the layer names its report SYNC-HAZARD-... and its text says "... hazard detected";
REM a log may hold either (the reference framework logs only the text), so both are searched.
REM It is told apart first, because the app also exits with an error code after one.
findstr /C:"SYNC-HAZARD" /C:"hazard detected" "!DIR!\Build\run.log" >nul
if not errorlevel 1 (
    echo.
    echo   The app ran with a synchronisation hazard:
    findstr /C:"SYNC-HAZARD" /C:"hazard detected" "!DIR!\Build\run.log"
    echo.
    echo   The image may well be correct. That is the point: a missing barrier
    echo   usually does not change the picture on the machine you test on.
    call :fail "Full output in !DIR!\Build\run.log"
    exit /b 1
)
if not "!APPRC!"=="0" (
    echo.
    if "!APPRC!"=="2" (
        echo   The app refused its command line, exit code 2:
    ) else if !APPRC! LSS 0 (
        echo   The app did not fail: it crashed ^(exit code !APPRC!, an exception such as an access violation^).
    ) else (
        echo   The app exited with code !APPRC!.
    )
    type "!DIR!\Build\run.log"
    call :fail "Full output in !DIR!\Build\run.log; the app's own log, with every line, in !OUTDIR!"
    exit /b 1
)
findstr /C:"Validation Error" "!DIR!\Build\run.log" >nul
if not errorlevel 1 (
    echo.
    echo   The app ran with validation errors:
    findstr /C:"Validation Error" "!DIR!\Build\run.log"
    call :fail "Full output in !DIR!\Build\run.log"
    exit /b 1
)
if not exist "!OUT!" (
    call :fail "The app ran but no capture was written to !OUT!."
    exit /b 1
)

if defined PROJECT (
    echo.
    echo   Your project !ID! built and ran. Its log and picture: !DIR!\Output\RunProject
    echo.
    exit /b 0
)

REM --- 5. the picture ---------------------------------------------------------
echo [5/5] checking what it drew
call "%~dp0shadertool.bat" --check-image "!OUT!" --spec "!SPEC!" > "%~dp0!DIR!\Build\image.log" 2>&1
set "RC=!errorlevel!"
type "%~dp0!DIR!\Build\image.log"
if not "!RC!"=="0" (
    call :fail "The picture is not what the assignment asked for. Details above." "%~dp0!DIR!\Build\image.log"
    exit /b 1
)

echo.
echo   All five stages passed for app !ID!.
set "FILES="
for %%F in ("!DIR!\Source\*.cpp") do set "FILES=!FILES! --file "%%~fF""
call "%~dp0tools\course\frgcourse.bat" record app !ID! pass !FILES! >nul 2>&1
echo   Your framework built it, your app ran it, and the picture is right.
echo.
exit /b 0

REM glfw: Apps\.frg\glfw\glfw3.lib, compiled once from the bundled GLFW 3.4 (the files its CMakeLists.txt builds for
REM Windows), with this script's cl and its C runtime: the GLFW that shadertool.bat builds uses another C runtime, and
REM does not link here. clean.bat removes it with Apps\.frg.
:glfw
if exist "Apps\.frg\glfw\glfw3.lib" exit /b 0
echo       GLFW first, once, from shadertool\third_party\glfw
if not exist "Apps\.frg\glfw" mkdir "Apps\.frg\glfw"
set "GLFW_SRC="
for %%S in (context init input monitor platform vulkan window egl_context osmesa_context null_init null_monitor ^
            null_window null_joystick win32_module win32_time win32_thread win32_init win32_joystick win32_monitor ^
            win32_window wgl_context) do set "GLFW_SRC=!GLFW_SRC! shadertool\third_party\glfw\src\%%S.c"
cl /nologo /c /O2 /W3 /D_GLFW_WIN32 /DUNICODE /D_UNICODE /D_CRT_SECURE_NO_WARNINGS !GLFW_SRC! /Fo:"Apps\.frg\glfw\\" ^
   > "Apps\.frg\glfw\glfw.log" 2>&1
if not errorlevel 1 lib /nologo /OUT:"Apps\.frg\glfw\glfw3.lib" Apps\.frg\glfw\*.obj >> "Apps\.frg\glfw\glfw.log" 2>&1
if exist "Apps\.frg\glfw\glfw3.lib" exit /b 0
findstr /C:"error" "Apps\.frg\glfw\glfw.log"
call :fail "GLFW did not build. Full output in Apps\.frg\glfw\glfw.log"
exit /b 1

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

REM Prints the message, then records the failure for the course pages; recording never fails the run.
:fail
echo.
echo   %~1
echo.
if defined PROJECT exit /b 0
if "%~2"=="" (call "%~dp0tools\course\frgcourse.bat" record app !ID! fail --error "%~1" >nul 2>&1) else (call "%~dp0tools\course\frgcourse.bat" record app !ID! fail --error "%~1" --errors-from "%~2" >nul 2>&1)
exit /b 0
