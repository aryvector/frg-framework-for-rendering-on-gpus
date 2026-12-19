@echo off
REM  Review.bat - reads your code the way a reviewer would. clang-tidy runs on
REM  every .cpp under src\ with the checks in .clang-tidy, and the script prints
REM  each warning, what the checks it names mean, and a count. None of it fails
REM  your tests: they are suggestions, to agree or disagree with.
REM
REM  clang-tidy is looked for in three places, in this order: on PATH; where
REM  the LLVM installer puts it (its installer cannot add itself to a PATH
REM  longer than 1024 characters, and says "PATH too long"); and in Visual
REM  Studio's "C++ Clang tools for Windows" component, which is on PATH only
REM  inside a Developer Command Prompt.
cd /d "%~dp0"
set "FRG_TIDY="
where clang-tidy >nul 2>&1
if not errorlevel 1 set "FRG_TIDY=clang-tidy"
if defined FRG_TIDY goto :have_tidy
if exist "%ProgramFiles%\LLVM\bin\clang-tidy.exe" set "FRG_TIDY=%ProgramFiles%\LLVM\bin\clang-tidy.exe"
if defined FRG_TIDY goto :have_tidy
set "FRG_VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%FRG_VSWHERE%" goto :no_tidy
REM Through a file rather than for /f, as FindCompiler.bat does: for /f runs the
REM command with cmd /c, which can strip the quotes from a path holding "(x86)".
"%FRG_VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Llvm.Clang -property installationPath >"%TEMP%\frg_vspath.txt" 2>nul
set "FRG_VSPATH="
set /p FRG_VSPATH=<"%TEMP%\frg_vspath.txt"
if not defined FRG_VSPATH goto :no_tidy
if exist "%FRG_VSPATH%\VC\Tools\Llvm\x64\bin\clang-tidy.exe" set "FRG_TIDY=%FRG_VSPATH%\VC\Tools\Llvm\x64\bin\clang-tidy.exe"
if defined FRG_TIDY goto :have_tidy

:no_tidy
echo.
echo   clang-tidy is not installed, so the review cannot run.
echo   It ships with the LLVM installer, or with Visual Studio's
echo   "C++ Clang tools for Windows" component in the installer.
echo   Looked on PATH, in %ProgramFiles%\LLVM\bin, and in Visual Studio.
echo.
exit /b 1

:have_tidy
dir /s /b src\*.cpp >nul 2>&1
if errorlevel 1 (
    echo.
    echo   Nothing to review yet - src\ is empty. Write an implementation first.
    echo.
    exit /b 0
)
set "VKINC="
REM The SDK's headers as system headers: clang-tidy reviews your
REM code, not Vulkan's (with -I it reported over 3000 lines of vulkan_core.h).
if defined VULKAN_SDK set VKINC=-isystem "%VULKAN_SDK%\Include"
echo.
echo Reviewing src\ with %FRG_TIDY%
echo.
REM One run per file, so nothing depends on clang-tidy expanding a wildcard itself:
REM src\ itself, then each module folder (src\Core\, src\Devices\, ...).
type nul > "%TEMP%\frg_review.txt"
for %%f in (src\*.cpp) do "%FRG_TIDY%" "%%f" --quiet -- -std=c++20 -Iinclude -isystem third_party %VKINC% >> "%TEMP%\frg_review.txt" 2>nul
for /d %%d in (src\*) do for %%f in (%%d\*.cpp) do "%FRG_TIDY%" "%%f" --quiet -- -std=c++20 -Iinclude -isystem third_party %VKINC% >> "%TEMP%\frg_review.txt" 2>nul

findstr /l /c:": error:" "%TEMP%\frg_review.txt" >nul
if errorlevel 1 goto :no_errors
echo   clang-tidy could not read all of your code. Its errors, first:
echo.
findstr /l /c:": error:" "%TEMP%\frg_review.txt"
echo.
:no_errors

set FRG_COUNT=0
for /f %%n in ('findstr /l /c:": warning:" "%TEMP%\frg_review.txt" ^| "%SystemRoot%\System32\find.exe" /c /v ""') do set FRG_COUNT=%%n
if "%FRG_COUNT%"=="0" goto :nothing

findstr /l /c:": warning:" "%TEMP%\frg_review.txt"
echo.
echo   What the checks named above mean:
findstr /l /c:"[performance-unnecessary-value-param]" "%TEMP%\frg_review.txt" >nul && echo     performance-unnecessary-value-param: a parameter copied on every call but only read. A const reference costs nothing and says the same thing.
findstr /l /c:"[performance-for-range-copy]" "%TEMP%\frg_review.txt" >nul && echo     performance-for-range-copy: each loop iteration copies an element. Use const auto^& unless you need your own copy.
findstr /l /c:"[performance-move-const-arg]" "%TEMP%\frg_review.txt" >nul && echo     performance-move-const-arg: a move that cannot happen, usually because the source is const. Drop the move or drop the const.
findstr /l /c:"[performance-no-automatic-move]" "%TEMP%\frg_review.txt" >nul && echo     performance-no-automatic-move: a move that cannot happen, usually because the source is const. Drop the move or drop the const.
findstr /l /c:"[readability-identifier-naming]" "%TEMP%\frg_review.txt" >nul && echo     readability-identifier-naming: does not match STYLE.md. Consistency is worth more here than any one choice.
findstr /l /c:"[cppcoreguidelines-pro-type-member-init]" "%TEMP%\frg_review.txt" >nul && echo     cppcoreguidelines-pro-type-member-init: a member with no initialiser. Default member initialisers are the cheapest bug prevention in the language.
findstr /l /c:"[bugprone-" "%TEMP%\frg_review.txt" >nul && echo     bugprone-...: a pattern that is legal and usually not what was meant.
echo.
echo   %FRG_COUNT% suggestion(s). None of these fail your tests.
echo   Where you disagree with one, write down why - that reasoning is worth
echo   more than silently following the tool.
echo.
exit /b 0

:nothing
echo   Nothing to suggest. That is a good sign, not an empty result -
echo   the checks cover copies, moves, const, naming and initialisation.
echo.
exit /b 0
