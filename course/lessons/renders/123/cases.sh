#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
# Lesson 123: what the answer's ValidateSbt and FillSbt say of the layouts measured in make.out (cases 3 to 7).
# bash cases.sh > cases.out     (no GPU and no layer used: the functions called are plain arithmetic)
set -eu
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh
D=$(cd "$(dirname "$0")" && pwd); F=/home/you/gpud-course/frg; B=$(mktemp -d)
g++ -std=c++20 -O1 -I "$F/include" -I "$F/src/RayTracing" "$D/cases.cpp" "${MAINTAINERS}/lessons/123/answer/src/RayTracing/ShaderBindingTable.cpp" -o "$B/cases" -lvulkan
"$B/cases"
rm -rf "$B"
