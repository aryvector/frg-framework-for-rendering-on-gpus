@echo off
setlocal enabledelayedexpansion
REM ---------------------------------------------------------------------------
REM  JudgeTests.bat - judge the tests you write in a testing lesson.
REM
REM    JudgeTests.bat 52       the tests in testing\52-*\MyTests.cpp
REM    JudgeTests.bat 52 --fresh   the same, after taking the course's MyTests.cpp again (yours moves to testing\.old\)
REM    JudgeTests.bat list     every testing lesson
REM    JudgeTests.bat DIR      the tests in DIR\MyTests.cpp, judged by DIR\judge.txt (FixIt runs a fixit of kind "tests" so)
REM
REM  Your tests are built once against the correct subject and once against each planted bug, then run on this GPU
REM  and on each pretend device the lesson's judge.txt names (this GPU with a layer in front of it that hides features,
REM  formats and size: tools\pretend-layer). They pass when they pass on the correct code, skip exactly where the device
REM  lacks what they need, and fail on every planted bug somewhere. Builds with MSVC: FindCompiler.bat finds
REM  it. Four stages: [1/4] build your tests  [2/4] build the pretend layer  [3/4] the correct code  [4/4] the bugs
REM ---------------------------------------------------------------------------
cd /d "%~dp0"

if /I "%~1"=="list" (
    for /d %%D in (testing\*) do (
        if exist "%%D\judge.txt" (
            call :field "%%D" title T
            set "N=%%~nxD"
            echo   !N:~0,2!   !T!
        )
    )
    exit /b 0
)
if not "%~1"=="" if exist "%~1\judge.txt" (
    set "DIR=%~1"
    goto :have_dir
)
echo %~1| findstr /R /X "[0-9][0-9]*" >nul
if errorlevel 1 (
    echo.
    echo   Usage:  JudgeTests.bat 52     judge the tests of one testing lesson
    echo           JudgeTests.bat list   every testing lesson
    echo.
    exit /b 2
)
set "N=0%~1"
set "N=!N:~-2!"
if %~1 GEQ 100 set "N=%~1"
set "DIR="
set COUNT=0
for /d %%D in (testing\!N!-*) do (
    set "DIR=%%D"
    set /a COUNT+=1
)
if not "!COUNT!"=="1" (
    echo.
    echo   Lesson !N! is not a testing lesson. JudgeTests.bat list shows them.
    echo.
    exit /b 2
)
call :field "!DIR!" title TITLE
echo Lesson !N! - !TITLE!
echo.
REM Your MyTests.cpp is your copy of originals\testing\NN-*\MyTests.cpp: made now if it is not there yet, brought up to
REM date if the course changed it and you did not (tools\course\MyCopies.ps1). --fresh takes the course's version again.
set "FRESH="
if /I "%~2"=="--fresh" set "FRESH=-Fresh"
for %%D in ("!DIR!") do set "NAME=%%~nxD"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\course\MyCopies.ps1" testing "!NAME!" !FRESH!
if errorlevel 1 exit /b 1

:have_dir
call :field "!DIR!" engine ENGINE

REM The subject calls your engine, so your engine must be right first: TestEngine records each lesson's last result.
set "PROGRESS=progress"
if defined FRG_PROGRESS_DIR set "PROGRESS=%FRG_PROGRESS_DIR%"
for %%L in (!ENGINE!) do (
    set "P=0%%L"
    set "P=!P:~-2!"
    if %%L GEQ 100 set "P=%%L"
    findstr /R /C:"status.:.pass" "!PROGRESS!\results\engine-!P!.json" >nul 2>&1
    if errorlevel 1 (
        echo   These tests run on your engine up to Lesson !P!, which has not passed yet.
        echo   Run  frg\TestEngine.bat %%L  until it passes, then come back: otherwise a test of
        echo   yours might fail because of your engine, not because of the code it tests.
        echo.
        exit /b 2
    )
)

call frg\FindCompiler.bat
if "%FRG_COMPILER_FOUND%"=="0" exit /b 1
if not defined VULKAN_SDK (
    echo   JudgeTests.bat needs the Vulkan SDK: VULKAN_SDK is not set.
    exit /b 1
)
set "PATH=%VULKAN_SDK%\Bin;%PATH%"
set "SHADERC_DEF="
set "SHADERC_LIB="
if exist "%VULKAN_SDK%\Include\shaderc\shaderc.hpp" if exist "%VULKAN_SDK%\Lib\shaderc_shared.lib" (
    set "SHADERC_DEF=/DFRG_HAS_SHADERC=1"
    set "SHADERC_LIB=shaderc_shared.lib"
)
set "B=!DIR!\build"
if exist "!B!" rmdir /s /q "!B!"
mkdir "!B!\obj\common" "!B!\obj\good" "!B!\obj\planted" "!B!\bin" "!B!\layer"
set "CFLAGS=/nologo /std:c++20 /EHsc /Zi /W3 /MP !SHADERC_DEF! /I frg\include /I frg\third_party /I frg\tests /I "!DIR!\subject" /I "%VULKAN_SDK%\Include""

echo [1/4] building your tests, against the correct code and each planted bug
set "ENGINE_SRC="
REM Your engine: one wildcard per module folder that holds a .cpp (an empty one would be an error).
if exist "frg\src\*.cpp" set "ENGINE_SRC=frg\src\*.cpp"
for /d %%D in (frg\src\*) do if exist "%%D\*.cpp" set "ENGINE_SRC=!ENGINE_SRC! %%D\*.cpp"
cl /c !CFLAGS! frg\tests\TestMain.cpp "!DIR!\MyTests.cpp" !ENGINE_SRC! /Fo:"!B!\obj\common\\" /Fd:"!B!\obj\common\\" > "!B!\obj\common.log" 2>&1
if errorlevel 1 call :failed "!B!\obj\common.log" & exit /b 1
cl /c !CFLAGS! "!DIR!\subject\*.cpp" /Fo:"!B!\obj\good\\" /Fd:"!B!\obj\good\\" > "!B!\obj\good.log" 2>&1
if errorlevel 1 call :failed "!B!\obj\good.log" & exit /b 1
cl /c !CFLAGS! "!DIR!\planted\*.cpp" /Fo:"!B!\obj\planted\\" /Fd:"!B!\obj\planted\\" > "!B!\obj\planted.log" 2>&1
if errorlevel 1 call :failed "!B!\obj\planted.log" & exit /b 1
set "LINK=/link /LIBPATH:"%VULKAN_SDK%\Lib" vulkan-1.lib !SHADERC_LIB!"
cl /nologo "!B!\obj\common\*.obj" "!B!\obj\good\*.obj" /Fe:"!B!\bin\good.exe" !LINK! > "!B!\bin\good.log" 2>&1
if errorlevel 1 call :failed "!B!\bin\good.log" & exit /b 1
for %%F in ("!DIR!\planted\*.cpp") do (
    cl /nologo "!B!\obj\common\*.obj" "!B!\obj\planted\%%~nF.obj" /Fe:"!B!\bin\%%~nF.exe" !LINK! > "!B!\bin\%%~nF.log" 2>&1
    if errorlevel 1 call :failed "!B!\bin\%%~nF.log" & exit /b 1
)

echo [2/4] building the pretend layer and the judge
cl /nologo /std:c++20 /EHsc /O1 /LD /I frg\include /I "%VULKAN_SDK%\Include" tools\pretend-layer\PretendLayer.cpp /Fe:"!B!\layer\VkLayer_frg_pretend.dll" /Fo:"!B!\layer\\" > "!B!\layer\build.log" 2>&1
if errorlevel 1 call :failed "!B!\layer\build.log" & exit /b 1
REM The manifest names the DLL beside it, so it is written here, in the build folder, with the DLL.
> "!B!\layer\VkLayer_frg_pretend.json" (
    echo {
    echo     "file_format_version": "1.1.2",
    echo     "layer": {
    echo         "name": "VK_LAYER_FRG_pretend",
    echo         "type": "GLOBAL",
    echo         "library_path": ".\\VkLayer_frg_pretend.dll",
    echo         "api_version": "1.4.357",
    echo         "implementation_version": "1",
    echo         "description": "The FRG course's pretend device: hides formats, features and image sizes named in FRG_PRETEND"
    echo     }
    echo }
)
cl /nologo /std:c++20 /EHsc /O1 /I frg\include /I "%VULKAN_SDK%\Include" tools\judge\Judge.cpp /Fe:"!B!\bin\Judge.exe" /Fo:"!B!\bin\\" !LINK! > "!B!\bin\judge.log" 2>&1
if errorlevel 1 call :failed "!B!\bin\judge.log" & exit /b 1
set "VALIDATION=no"
if exist "%VULKAN_SDK%\Bin\VkLayer_khronos_validation.dll" set "VALIDATION=yes"
echo.

REM [3/4] and [4/4]: the judge runs every version in every world.
set "ROOT=%CD%"
pushd frg
set "FRG_NO_RECORD=1"
"!ROOT!\!B!\bin\Judge.exe" "!ROOT!\!DIR!\judge.txt" "!ROOT!\!B!\bin" "!ROOT!\!B!\layer" !VALIDATION! > "!ROOT!\!B!\judge.out" 2>&1
set RC=!errorlevel!
popd
findstr /V /C:"Loader Message" "!B!\judge.out"
exit /b !RC!

REM :failed <log> - what did not build, from its log
:failed
echo.
echo   It did not build:
findstr /C:"error" "%~1"
echo.
echo   Full output in %~1
echo.
exit /b 0

REM :field <folder> <name> <variable> - the value of "name:" in the folder's judge.txt, without leading spaces
:field
set "FIELD="
for /f "usebackq tokens=1,* delims=:" %%a in ("%~1\judge.txt") do (
    if /I "%%a"=="%~2" set "FIELD=%%b"
)
:field_trim
if "!FIELD:~0,1!"==" " (
    set "FIELD=!FIELD:~1!"
    goto :field_trim
)
set "%~3=!FIELD!"
exit /b 0
