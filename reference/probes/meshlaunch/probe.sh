#!/usr/bin/env bash
# probe.sh: the mesh-launch probe on Linux. Compiles the two shaders with glslangValidator, builds probe.cpp with g++,
# runs it, and saves the report to meshlaunch_report.txt beside this file. Exit code: the probe's (0: every shape ran
# every workgroup).
set -u
cd "$(dirname "$0")"
W=$(mktemp -d)
glslangValidator -V --target-env vulkan1.3 count.task -o "$W/count.task.spv" > "$W/shaders.log" 2>&1 &&
glslangValidator -V --target-env vulkan1.3 count.mesh -o "$W/count.mesh.spv" >> "$W/shaders.log" 2>&1 || { cat "$W/shaders.log"; exit 2; }
g++ -std=c++20 -O2 -Wall -Wextra -Wno-missing-field-initializers probe.cpp -lvulkan -o "$W/meshlaunch_probe" 2> "$W/build.log" || { cat "$W/build.log"; exit 2; }
"$W/meshlaunch_probe" "$W/count.task.spv" "$W/count.mesh.spv" > meshlaunch_report.txt 2>&1
r=$?
cat meshlaunch_report.txt
exit $r
