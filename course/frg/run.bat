@echo off
REM run.bat - build your app and run it.
cd /d "%~dp0"
call "%~dp0build.bat" || exit /b 1
echo.
build\FrgApp.exe %*
