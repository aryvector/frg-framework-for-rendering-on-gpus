@echo off
setlocal enabledelayedexpansion
REM build.bat - compile your app in app\main.cpp. No tests.
cd /d "%~dp0"
if not exist build mkdir build
call "%~dp0FindCompiler.bat"
if "%FRG_COMPILER_FOUND%"=="0" exit /b 1

REM Your framework's sources and the Vulkan headers: EngineEnv.bat finds both, for every script that builds it.
call "%~dp0EngineEnv.bat" vulkan
if errorlevel 1 exit /b 1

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

REM Every .cpp: src\ itself and each module folder (src\Core\*.cpp ...), as EngineEnv.bat lists them.
set "SRC=!FRG_ENGINE_SRC!"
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
