@echo off
setlocal
REM ---------------------------------------------------------------------------
REM  VerifySpecs.bat <course folder> [check name ...]
REM
REM  Every spec check in the course on this machine's GPU: verify_specs.cpp, built here with cl, runs the checks listed in
REM  spec_checks.txt - shadertool renders, method checks, and the images the measuring programs make. The same list and the same
REM  program the Linux verification uses. Called by VerifyWindows.bat --references (test 24); runs on its own too.
REM  Exit code 0 only if every check passed.
REM ---------------------------------------------------------------------------
set "BUNDLE=%~dp0"
if "%~1"=="" goto :usage
set "COURSE=%~f1"
if not exist "%COURSE%\shadertool.bat" goto :usage
call "%COURSE%\frg\FindCompiler.bat" > "%TEMP%\frg_specs_find.txt" 2>&1
cd /d "%BUNDLE%"
if not "%FRG_COMPILER_FOUND%"=="1" goto :no_compiler
if not defined VULKAN_SDK goto :no_sdk
set "PATH=%VULKAN_SDK%\Bin;%PATH%"
REM  The checks that name a lesson would record it in the course's progress; the maintainer's runs record nothing.
set "FRG_NO_RECORD=1"
echo   building the verifier ...
cl /nologo /std:c++20 /EHsc /O2 /I "%COURSE%\frg\include" /I "%COURSE%\frg\third_party" "%BUNDLE%verify_specs.cpp" /Fe:"%TEMP%\frg_verify_specs.exe" /Fo:"%TEMP%\\" > "%TEMP%\frg_specs_build.txt" 2>&1
if errorlevel 1 goto :build_failed
echo   running every spec check - the measuring programs build first, which takes a while ...
"%TEMP%\frg_verify_specs.exe" "%BUNDLE%." "%COURSE%" "%COURSE%\shadertool.bat" %2 %3 %4 %5 %6 %7 %8 %9
exit /b %errorlevel%

:usage
echo   usage: VerifySpecs.bat ^<course folder^> [check name ...]
exit /b 2
:no_compiler
echo   No C++ compiler was found: see frg\CheckSetup.bat.
exit /b 2
:no_sdk
echo   VULKAN_SDK is not set: the verifier needs the SDK's glslangValidator and vulkan-1.lib.
exit /b 2
:build_failed
echo   The verifier did not build. The compiler said:
type "%TEMP%\frg_specs_build.txt"
exit /b 2
