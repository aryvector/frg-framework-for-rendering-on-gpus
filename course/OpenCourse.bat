@echo off
rem OpenCourse.bat - serve the course on this machine and open it where you left off.
rem   OpenCourse.bat          port 8123 (or the next free one)
rem   OpenCourse.bat 9000     another port
rem Keep the window open while you work; closing it stops the server.
cd /d "%~dp0"
rem Your copies of the fixits and MyTests.cpp files, so the files the pages name are there (tools\course\MyCopies.ps1).
powershell -NoProfile -ExecutionPolicy Bypass -File tools\course\MyCopies.ps1 all
call tools\course\frgcourse.bat serve %*
