@echo off
REM ---------------------------------------------------------------------------
REM  EngineEnv.bat [vulkan] - the one place that says which files make up your framework, and where the Vulkan
REM  headers are. TestEngine.bat, build.bat, RunApps.bat, FixIt.bat and JudgeTests.bat call it, so all five build
REM  the same files.
REM
REM    FRG_ENGINE_SRC  one wildcard per folder that holds a .cpp: src\*.cpp (a file left in src\ itself) and
REM                    src\<Module>\*.cpp, written from the folder the caller is in (frg\ or the course folder).
REM                    Empty while frg\src\ holds no .cpp.
REM    FRG_VK_INC      with "vulkan": the Vulkan SDK's include folder. When it cannot be found, this says why and
REM                    returns 1.
REM ---------------------------------------------------------------------------
setlocal
set "PRE=frg\"
if /I "%CD%\"=="%~dp0" set "PRE="
set "SRCS="
if exist "%PRE%src\*.cpp" set "SRCS=%PRE%src\*.cpp"
for /d %%D in ("%PRE%src\*") do if exist "%%~D\*.cpp" call set "SRCS=%%SRCS%% %%~D\*.cpp"
set "VKI="
if /I not "%~1"=="vulkan" goto :done
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Include\vulkan\vulkan.h" set "VKI=%VULKAN_SDK%\Include"
if not defined VKI if defined VULKAN_SDK if exist "%VULKAN_SDK%\include\vulkan\vulkan.h" set "VKI=%VULKAN_SDK%\include"
if defined VKI goto :done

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
endlocal & set "FRG_ENGINE_SRC=%SRCS%" & set "FRG_VK_INC="
exit /b 1

:done
endlocal & set "FRG_ENGINE_SRC=%SRCS%" & set "FRG_VK_INC=%VKI%"
exit /b 0
