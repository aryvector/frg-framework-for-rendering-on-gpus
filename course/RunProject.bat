@echo off
REM ---------------------------------------------------------------------------
REM  RunProject.bat - build and run one of your own projects (Projects\NAME),
REM  made on FRG Hub's Projects page.
REM
REM  Usage:  RunProject.bat NAME          build it and run it offscreen
REM          RunProject.bat NAME window   built with GLFW and run in a window,
REM                                       until you close the window
REM
REM  It is RunApps.bat's stages 1, 2 and 4: your framework builds, your project's
REM  Source\*.cpp builds against it, and it runs (exit code 0, a capture, no
REM  validation error). A project has no checks of its own: nothing is recorded.
REM  The run writes into Projects\NAME\Output\RunProject.
REM ---------------------------------------------------------------------------
call "%~dp0RunApps.bat" project %*
exit /b %errorlevel%
