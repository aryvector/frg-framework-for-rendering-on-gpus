@echo off
setlocal
REM Builds the frame-debugger practice program. Then:  practice --bug 1 --out bug1.png
cd /d "%~dp0"
call "%~dp0..\..\frg\FindCompiler.bat"
if "%FRG_COMPILER_FOUND%"=="0" exit /b 1
if not defined VULKAN_SDK (
    echo.
    echo   VULKAN_SDK is not set. Install the Vulkan SDK, then open a NEW terminal:
    echo   variables an installer sets do not reach terminals already open.
    echo.
    exit /b 1
)
cl /nologo /std:c++20 /EHsc /O1 /I "%VULKAN_SDK%\Include" Practice.cpp /Fe:practice.exe /link "%VULKAN_SDK%\Lib\vulkan-1.lib"
if errorlevel 1 exit /b 1
echo.
echo   built practice.exe - try:  practice --bug 1 --out bug1.png
