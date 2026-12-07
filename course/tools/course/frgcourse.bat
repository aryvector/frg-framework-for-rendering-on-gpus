@echo off
rem frgcourse.bat <command> ... - the course helper (server, recording, check dispatch).
rem Builds it on first use, like shadertool.bat, then runs it from YOUR current directory.
setlocal
rem CMake takes an RC variable as the resource compiler; the scripts that call this one keep an exit code in RC.
set "RC="
set "TOOL=%~dp0"
rem It builds again when its source differs from the copy kept beside the exe at the last build: a new course zip
rem unpacked over an old one then never runs the old helper.
set "BUILD="
if not exist "%TOOL%build\Release\frgcourse.exe" set "BUILD=1"
fc /b "%TOOL%frgcourse.cpp" "%TOOL%build\built-from\frgcourse.cpp" >nul 2>&1 || set "BUILD=1"
fc /b "%TOOL%Progress.hpp" "%TOOL%build\built-from\Progress.hpp" >nul 2>&1 || set "BUILD=1"
if defined BUILD (
    echo building the course helper ^(first run, or its source changed^)... 1>&2
    cmake -S "%TOOL%." -B "%TOOL%build" >nul || exit /b 1
    cmake --build "%TOOL%build" --config Release >nul || (echo   the build failed: if the course window is open, close it and run this again 1>&2 & exit /b 1)
    if not exist "%TOOL%build\built-from" mkdir "%TOOL%build\built-from"
    copy /y "%TOOL%frgcourse.cpp" "%TOOL%build\built-from\" >nul
    copy /y "%TOOL%Progress.hpp" "%TOOL%build\built-from\" >nul
)
"%TOOL%build\Release\frgcourse.exe" %*
exit /b %ERRORLEVEL%
