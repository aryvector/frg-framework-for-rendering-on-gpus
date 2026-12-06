#!/usr/bin/env bash
# Build shadertool with the bundled GLFW (the path Windows takes) and check lesson 02 with it.
# Needs the X11 development headers on Linux: libxinerama-dev libxcursor-dev libxi-dev libxrandr-dev.
set -u; COURSE=${1:?course folder}; B=$(mktemp -d)
cmake -S "$COURSE/shadertool" -B "$B" -DCMAKE_BUILD_TYPE=Release -DSHADERTOOL_BUNDLED_GLFW=ON >/dev/null 2>&1 || { echo "  bundled GLFW: configure failed"; exit 1; }
cmake --build "$B" -j8 >/dev/null 2>&1 || { echo "  bundled GLFW: build failed"; exit 1; }
f=$(mktemp --suffix=.frag); printf '#version 450\nlayout(location = 0) out vec4 c;\nvoid main() { c = vec4(1.0, 128.0 / 255.0, 0.0, 1.0); }\n' > "$f"
out=$(cd "$COURSE" && FRG_NO_RECORD=1 "$B/shadertool" --file "$f" --check shader-specs/lesson02.spec 2>&1 | grep passing)
rm -rf "$B" "$f"; echo "  bundled GLFW: shadertool builds and checks lesson 02 —${out}"
