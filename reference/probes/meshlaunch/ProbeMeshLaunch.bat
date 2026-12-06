@echo off
setlocal
REM ---------------------------------------------------------------------------
REM  ProbeMeshLaunch.bat <course folder> - which task workgroups a mesh draw runs on your GPU.
REM
REM    ProbeMeshLaunch.bat C:\path\to\gpud-course
REM
REM  It finds your compiler with the course's frg\FindCompiler.bat, compiles the two shaders with
REM  the Vulkan SDK's glslangValidator, builds probe.cpp, runs it, and saves the report to
REM  meshlaunch_report.txt beside this file. Exit code 0: every shape ran every workgroup.
REM ---------------------------------------------------------------------------
cd /d "%~dp0"
set RESULT=2
if "%~1"=="" goto :usage
set "FRG_COURSE=%~f1"
if "%FRG_COURSE:~-1%"=="\" set "FRG_COURSE=%FRG_COURSE:~0,-1%"
if not exist "%FRG_COURSE%\frg\FindCompiler.bat" goto :no_course

echo.
echo Lesson 90b - which task workgroups run
echo.

call "%FRG_COURSE%\frg\FindCompiler.bat"
REM Setting up Visual Studio can change the current folder: come back.
cd /d "%~dp0"
if not "%FRG_COMPILER_FOUND%"=="1" goto :no_compiler

if not defined VULKAN_SDK goto :no_sdk
set "FRG_VK_INC="
if exist "%VULKAN_SDK%\Include\vulkan\vulkan_core.h" set "FRG_VK_INC=%VULKAN_SDK%\Include"
if not defined FRG_VK_INC if exist "%VULKAN_SDK%\include\vulkan\vulkan_core.h" set "FRG_VK_INC=%VULKAN_SDK%\include"
if not defined FRG_VK_INC goto :no_sdk
set "FRG_VK_LIB=%VULKAN_SDK%\Lib\vulkan-1.lib"
if not exist "%FRG_VK_LIB%" set "FRG_VK_LIB=%VULKAN_SDK%\lib\vulkan-1.lib"
if not exist "%FRG_VK_LIB%" goto :no_sdk

set "FRG_GLSLANG=glslangValidator"
where glslangValidator >nul 2>&1
if errorlevel 1 set "FRG_GLSLANG=%VULKAN_SDK%\Bin\glslangValidator.exe"
echo   compiling the shaders ...
"%FRG_GLSLANG%" -V --target-env vulkan1.3 count.task -o count.task.spv > shaders.log 2>&1
if errorlevel 1 goto :shader_failed
"%FRG_GLSLANG%" -V --target-env vulkan1.3 count.mesh -o count.mesh.spv >> shaders.log 2>&1
if errorlevel 1 goto :shader_failed

echo   building meshlaunch_probe.exe with %FRG_CXX% ...
if /I "%FRG_CXX%"=="cl" goto :build_cl
%FRG_CXX% -std=c++20 -O2 probe.cpp -I "%FRG_VK_INC%" "%FRG_VK_LIB%" -o meshlaunch_probe.exe > build.log 2>&1
goto :built
:build_cl
cl /nologo /EHsc /std:c++20 /O2 /W3 probe.cpp /I "%FRG_VK_INC%" /Fe:meshlaunch_probe.exe /link "%FRG_VK_LIB%" > build.log 2>&1
:built
if errorlevel 1 goto :build_failed
if not exist meshlaunch_probe.exe goto :build_failed

echo   running it ...
echo.
meshlaunch_probe.exe count.task.spv count.mesh.spv > meshlaunch_report.txt 2>&1
set RESULT=%errorlevel%
type meshlaunch_report.txt
echo.
echo   The report is saved in %~dp0meshlaunch_report.txt - please send it.
goto :done

:usage
echo.
echo   Usage:  ProbeMeshLaunch.bat C:\path\to\gpud-course
echo   The course folder is needed for its frg\FindCompiler.bat.
goto :done
:no_course
echo.
echo   %FRG_COURSE% has no frg\FindCompiler.bat - is it the course folder (the one with RunApps.bat)?
goto :done
:no_compiler
echo.
echo   No C++ compiler was found. Run frg\CheckSetup.bat in the course to see what is installed.
goto :done
:no_sdk
echo.
echo   The Vulkan SDK was not found: VULKAN_SDK is not set, or its headers or vulkan-1.lib are missing.
goto :done
:shader_failed
echo.
echo   A shader did not compile. shaders.log has the messages:
echo.
type shaders.log
goto :done
:build_failed
echo.
echo   The build failed. probe.cpp was built here with g++ (Linux) and checked against the Windows headers with
echo   MinGW's g++, never with MSVC, so these messages are exactly what is needed. From build.log:
echo.
type build.log
goto :done

:done
echo.
exit /b %RESULT%
