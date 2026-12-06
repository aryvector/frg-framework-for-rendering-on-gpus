#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 128's check on the five sets of barriers: bash plans.sh COURSE > plans.out
# plans.cpp is compiled with the lesson's answer (answer/src/RayTracing/HybridFrame.cpp), against the course's headers;
# the answer's "Pch.hpp" is the course's frg/src/RayTracing/Pch.hpp.
set -eu
D=$(cd "$(dirname "$0")" && pwd); C=${1:-/home/you/gpud-course}; B=$(mktemp -d)
g++ -std=c++20 -I "$C/frg/include" -I "$C/frg/src/RayTracing" "$D/plans.cpp" "${MAINTAINERS}/lessons/128/answer/src/RayTracing/HybridFrame.cpp" \
    -o "$B/plans"
"$B/plans"
rm -rf "$B"
