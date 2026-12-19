@echo off
REM ---------------------------------------------------------------------------
REM  CheckSetup.bat - report what is installed, before you try to build.
REM  Run this first if anything is not working.
REM ---------------------------------------------------------------------------
echo.
echo FRG setup check
echo ===============
echo.

set "VSW=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSW%" set "VSW=%ProgramFiles%\Microsoft Visual Studio\Installer\vswhere.exe"

if not exist "%VSW%" goto :no_vs
echo Visual Studio installations:
"%VSW%" -latest -products * -property displayName
"%VSW%" -latest -products * -property installationPath
echo.
echo C++ compiler tools (the "Desktop development with C++" workload):
"%VSW%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%TEMP%\frg_vc.txt" 2>nul
for %%A in ("%TEMP%\frg_vc.txt") do if %%~zA GTR 0 goto :have_vc
echo   NOT INSTALLED.
echo.
echo   This is the problem. Visual Studio installs the IDE and the C++
echo   compiler separately. Open "Visual Studio Installer" from the Start
echo   menu, press Modify, tick "Desktop development with C++", Modify again.
echo.
goto :tools

:have_vc
type "%TEMP%\frg_vc.txt"
echo   installed.
echo.
goto :tools

:no_vs
echo Visual Studio: not found (vswhere.exe is absent)
echo.

:tools
echo Other tools on PATH:
where cmake              >nul 2>&1 && echo   cmake             yes || echo   cmake             NO  (needed for shadertool and OpenCourse)
where glslangValidator   >nul 2>&1 && echo   glslangValidator  yes || echo   glslangValidator  NO  (Vulkan SDK, shadertool only)
echo.
if defined VULKAN_SDK goto :vk_set
echo VULKAN_SDK: not set in this shell.
echo   If you have just installed the SDK, open a NEW terminal. Variables set
echo   by an installer do not reach shells that were already running.
goto :vk_done
:vk_set
echo VULKAN_SDK = %VULKAN_SDK%
if exist "%VULKAN_SDK%\Include\vulkan\vulkan.h" echo   vulkan.h  found
if not exist "%VULKAN_SDK%\Include\vulkan\vulkan.h" echo   vulkan.h  NOT FOUND under Include\vulkan\
:vk_done
echo.
echo Vulkan devices:
set "VKI=vulkaninfoSDK"
where %VKI% >nul 2>&1
if errorlevel 1 set "VKI=vulkaninfo"
where %VKI% >nul 2>&1
if errorlevel 1 goto :no_vulkaninfo
%VKI% --summary > "%TEMP%\frg_vkinfo.txt" 2>&1
findstr /C:"deviceName" "%TEMP%\frg_vkinfo.txt"
if not errorlevel 1 goto :vk_devices_done
echo   NONE. Without a Vulkan driver every GPU test is skipped: see docs\WINDOWS-SETUP.md,
echo   "If something still fails" (VK_ERROR_INCOMPATIBLE_DRIVER).
goto :vk_devices_done
:no_vulkaninfo
echo   not checked: vulkaninfo is not on PATH (the Vulkan SDK's Bin folder has it).
:vk_devices_done
echo.
echo Now trying to locate a compiler:
call "%~dp0FindCompiler.bat"
echo.
if "%FRG_COMPILER_FOUND%"=="1" echo Result: ready to build with %FRG_CXX%
if "%FRG_COMPILER_FOUND%"=="0" echo Result: no compiler available yet
echo.
REM Double-clicked, the window would close before you could read this. Not in VS Code,
REM whose terminal stays open, and not when another script calls this one.
if defined TERM_PROGRAM goto :eof
echo %cmdcmdline% | "%SystemRoot%\System32\find.exe" /i "%~nx0" >nul && pause
REM A report that ran to the end succeeded, whatever it found: the last command must not decide.
exit /b 0
