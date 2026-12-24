#!/usr/bin/env bash
# OpenCourse.sh - serve the course on this machine and open it where you left off.
#   ./OpenCourse.sh          port 8123 (or the next free one)
#   ./OpenCourse.sh 9000     another port
# Keep the terminal open while you work; closing it, or Ctrl-C, stops the server.
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1
# Your copies of the fixits and MyTests.cpp files, so the files the pages name are there (tools/course/MyCopies.sh).
tools/course/MyCopies.sh all
exec tools/course/frgcourse.sh serve "$@"
