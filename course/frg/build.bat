@echo off
setlocal enabledelayedexpansion
REM build.bat - compile your app in app\main.cpp. No tests.
cd /d "%~dp0"
if not exist build mkdir build
call "%~dp0FindCompiler.bat"
if "%FRG_COMPILER_FOUND%"=="0" exit /b 1

set FRG_VK_INC=
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Include\vulkan\vulkan.h" set "FRG_VK_INC=%VULKAN_SDK%\Include"
if not defined FRG_VK_INC if defined VULKAN_SDK if exist "%VULKAN_SDK%\include\vulkan\vulkan.h" set "FRG_VK_INC=%VULKAN_SDK%\include"
if not defined FRG_VK_INC echo   Vulkan headers not found. Open a new terminal, or set VULKAN_SDK. & exit /b 1

REM src\ is empty until the first lesson is implemented. Letting the compiler
REM report that gives "Cannot open source file: 'src\*.cpp'", which reads like
REM a broken build rather than a normal starting state.
dir /s /b src\*.cpp >nul 2>&1
if errorlevel 1 (
    echo.
    echo   Nothing to build yet - frg\src\ contains no .cpp files.
    echo.
    echo   The app in app\main.cpp needs the library you are writing. Start
    echo   with lesson 01: open lessons\01-unique-handle.html and run
    echo     TestEngine.bat 1
    echo.
    exit /b 1
)

REM Every .cpp, each named: src\ itself and each module folder (src\Core\Log.cpp ...).
set "SRC="
for %%F in (src\*.cpp) do set "SRC=!SRC! %%F"
for /d %%D in (src\*) do for %%F in (%%D\*.cpp) do set "SRC=!SRC! %%F"
echo building app with %FRG_CXX%...
cl /nologo /std:c++20 /EHsc /Zi /I include /I third_party /I "%FRG_VK_INC%" app\main.cpp !SRC! /Fe:build\FrgApp.exe /Fo:build\ /Fd:build\ /link /LIBPATH:"%VULKAN_SDK%\Lib" vulkan-1.lib > build\app.log 2>&1
if not errorlevel 1 goto :ok
echo.
findstr /C:"unresolved external" build\app.log >nul
if not errorlevel 1 echo Not implemented yet - see build\app.log
findstr /C:"error" build\app.log
exit /b 1
:ok
echo built build\FrgApp.exe
