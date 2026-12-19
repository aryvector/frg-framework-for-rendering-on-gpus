@echo off
setlocal
REM ---------------------------------------------------------------------------
REM  VerifyCoopMat.bat - Lesson 153's cooperative path, on your GPU.
REM
REM    VerifyCoopMat.bat             build, run, report - and wait for a key at the end
REM    VerifyCoopMat.bat --no-pause  the same, without waiting (VerifyWindows.bat uses this)
REM
REM  It finds your compiler the way build.bat does, compiles the two shaders with the
REM  Vulkan SDK's glslangValidator, builds build153.cpp, runs it, and saves the report
REM  to coopmat_report.txt beside this file. Exit code 0: everything passed.
REM ---------------------------------------------------------------------------
cd /d "%~dp0"
set FRG_PAUSE=1
if /I "%~1"=="--no-pause" set FRG_PAUSE=0
set RESULT=2

echo.
echo Lesson 153 - the cooperative-matrix check
echo.

REM The compiler, found the same way as every other script in the course.
call "%~dp0..\..\..\frg\FindCompiler.bat"
REM Setting up Visual Studio can change the current folder: come back.
cd /d "%~dp0"
if not "%FRG_COMPILER_FOUND%"=="1" goto :no_compiler

REM The Vulkan SDK: headers new enough for VK_KHR_cooperative_matrix, and the loader library.
if not defined VULKAN_SDK goto :no_sdk
set "FRG_VK_INC="
if exist "%VULKAN_SDK%\Include\vulkan\vulkan_core.h" set "FRG_VK_INC=%VULKAN_SDK%\Include"
if not defined FRG_VK_INC if exist "%VULKAN_SDK%\include\vulkan\vulkan_core.h" set "FRG_VK_INC=%VULKAN_SDK%\include"
if not defined FRG_VK_INC goto :no_sdk
findstr /c:"VK_KHR_cooperative_matrix" "%FRG_VK_INC%\vulkan\vulkan_core.h" >nul
if errorlevel 1 goto :old_sdk
set "FRG_VK_LIB=%VULKAN_SDK%\Lib\vulkan-1.lib"
if not exist "%FRG_VK_LIB%" set "FRG_VK_LIB=%VULKAN_SDK%\lib\vulkan-1.lib"
if not exist "%FRG_VK_LIB%" goto :no_sdk

REM The shaders, compiled here: clean.bat removes .spv files as build output, so none are shipped.
set "FRG_GLSLANG=glslangValidator"
where glslangValidator >nul 2>&1
if errorlevel 1 set "FRG_GLSLANG=%VULKAN_SDK%\Bin\glslangValidator.exe"
echo   compiling the shaders ...
"%FRG_GLSLANG%" -V --target-env vulkan1.3 portable.comp -o portable.spv > shaders.log 2>&1
if errorlevel 1 goto :shader_failed
"%FRG_GLSLANG%" -V --target-env vulkan1.3 coopmat.comp -o coopmat.spv >> shaders.log 2>&1
if errorlevel 1 goto :shader_failed
if not exist "%VULKAN_SDK%\Bin\spirv-val.exe" goto :no_val
"%VULKAN_SDK%\Bin\spirv-val.exe" --target-env vulkan1.3 portable.spv >> shaders.log 2>&1
if errorlevel 1 goto :shader_failed
"%VULKAN_SDK%\Bin\spirv-val.exe" --target-env vulkan1.3 coopmat.spv >> shaders.log 2>&1
if errorlevel 1 goto :shader_failed
echo   both shaders compiled, and spirv-val found nothing wrong
goto :build
:no_val
echo   both shaders compiled; spirv-val is not in this SDK, so they were not validated

:build
echo   building coopmat_check.exe with %FRG_CXX% ...
cl /nologo /EHsc /std:c++20 /O2 /W3 build153.cpp /I "%FRG_VK_INC%" /Fe:coopmat_check.exe /link "%FRG_VK_LIB%" > build.log 2>&1
if errorlevel 1 goto :build_failed
if not exist coopmat_check.exe goto :build_failed

echo   running it ...
echo.
"%~dp0coopmat_check.exe" windows153 > coopmat_report.txt 2>&1
set RESULT=%errorlevel%
type coopmat_report.txt
echo.
echo   The report is saved in %~dp0coopmat_report.txt
if "%RESULT%"=="0" echo   Exit code 0: every check passed.
if not "%RESULT%"=="0" echo   Exit code %RESULT%: the report above names each check that failed.
goto :done

:no_compiler
echo.
echo   No C++ compiler was found. Run frg\CheckSetup.bat to see what is installed.
goto :done
:no_sdk
echo.
echo   The Vulkan SDK was not found: VULKAN_SDK is not set, or its headers or vulkan-1.lib are missing.
echo   Install the Vulkan SDK, then open a new terminal.
goto :done
:old_sdk
echo.
echo   This Vulkan SDK is too old for cooperative matrices: 1.3.255 or newer is needed.
echo   It is at %VULKAN_SDK%.
goto :done
:shader_failed
echo.
echo   A shader did not compile or validate. shaders.log has the messages:
echo.
type shaders.log
goto :done
:build_failed
echo.
echo   The build failed. These messages are exactly what is needed. From build.log:
echo.
type build.log
goto :done

:done
echo.
if "%FRG_PAUSE%"=="1" pause
exit /b %RESULT%
