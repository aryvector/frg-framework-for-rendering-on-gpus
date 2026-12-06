#!/usr/bin/env bash
# Lesson 75: the app's shader with its reference declared const, compiled as shadertool compiles it: const.sh > const.txt
D=$(cd "$(dirname "$0")" && pwd)
glslangValidator -V --target-env vulkan1.3 "$D/const.comp" -o /dev/null 2>&1 | sed "s|$D/||"
