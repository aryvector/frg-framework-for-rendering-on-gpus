@echo off
REM ---------------------------------------------------------------------------
REM  build.bat - build FRG and its apps, from this folder.
REM
REM  Usage:  build.bat          FRG and every app in apps\ (Release), then FRG
REM                             installed into install\ for other projects
REM          build.bat check    the same, then the first app in apps\ runs
REM                             offscreen for three frames: it must end with
REM                             exit code 0 and write its picture
REM
REM  Needs CMake and Visual Studio's C++ tools (the course's), and the Vulkan SDK
REM  (VULKAN_SDK set, as its installer does). Each app ends up in
REM  build\apps\NAME\Release\NAME.exe, with its Source\ (its shaders) and
REM  shaderc_shared.dll beside it: copy that folder to give the app to someone.
REM ---------------------------------------------------------------------------
setlocal enabledelayedexpansion
cd /d "%~dp0"
where cmake >nul 2>nul
if errorlevel 1 goto :no_cmake

echo [1/3] configuring with CMake
cmake -S . -B build
if errorlevel 1 goto :failed
echo [2/3] building FRG and the apps, Release
cmake --build build --config Release --parallel
if errorlevel 1 goto :failed
echo [3/3] installing FRG into install\
cmake --install build --config Release --prefix install
if errorlevel 1 goto :failed
if /I not "%~1"=="check" goto :built

set "APP="
for /d %%D in (apps\*) do if not defined APP if exist "%%D\CMakeLists.txt" set "APP=%%~nxD"
if not defined APP goto :no_app
REM A Visual Studio build puts the program in Release\; a one-configuration generator, such as Ninja, beside it.
set "EXE=build\apps\!APP!\Release\!APP!.exe"
if not exist "!EXE!" set "EXE=build\apps\!APP!\!APP!.exe"
if not exist "!EXE!" goto :no_exe
set "OUT=%CD%\build\check"
if exist "!OUT!" rmdir /s /q "!OUT!"
mkdir "!OUT!"
echo [check] running !APP! offscreen for three frames
"!EXE!" --frames 3 --output_folder "!OUT!" --output_image "!OUT!\check.png"
set "RC=!errorlevel!"
if not "!RC!"=="0" goto :app_failed
if not exist "!OUT!\check.png" goto :no_picture
echo.
echo   PASS: FRG built, and !APP! ran and drew its picture, build\check\check.png.
echo.
exit /b 0

:built
echo.
echo   Built. The apps are in build\apps; FRG is installed in install\.
echo.
exit /b 0

:no_cmake
echo.
echo   CMake is not found. Install it from cmake.org, or with Visual Studio's C++ tools, then open a new terminal.
echo.
exit /b 1

:failed
echo.
echo   The build stopped: the lines above say why.
echo.
exit /b 1

:no_app
echo.
echo   There is no app in apps\ to run.
echo.
exit /b 1

:no_exe
echo.
echo   !APP! was built, but its program is not found in build\apps\!APP!.
echo.
exit /b 1

:app_failed
echo.
echo   !APP! ended with exit code !RC!. Its log and run summary are in build\check.
echo.
exit /b 1

:no_picture
echo.
echo   !APP! ran, but wrote no picture to build\check\check.png.
echo.
exit /b 1
