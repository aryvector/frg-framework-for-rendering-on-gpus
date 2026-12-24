#!/usr/bin/env bash
# RunProject.sh - build and run one of your own projects (Projects/NAME), made on FRG Hub's Projects page.
#
#   ./RunProject.sh NAME          build it and run it offscreen
#   ./RunProject.sh NAME window   built with GLFW and run in a window, until you close the window
#
# It is RunApps.sh's stages 1, 2 and 4: your framework builds, your project's Source/*.cpp builds against it, and it runs
# (exit code 0, a capture, no validation error). A project has no checks of its own: nothing is recorded.
# The run writes into Projects/NAME/Output/RunProject.
exec "$(dirname "${BASH_SOURCE[0]}")/RunApps.sh" project "$@"
