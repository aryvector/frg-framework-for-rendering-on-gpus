#!/usr/bin/env bash
# Lesson 117: compiles constants.comp and prints each folded constant: 100 + committed none, 200 + committed triangle,
# 300 + candidate triangle, 400 + candidate AABB. bash constants.sh > constants.out
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
glslangValidator -V --target-env vulkan1.2 -H "$D/constants.comp" -o "$B/c.spv" > "$B/dump.txt"
for n in 10 20 30 40; do
    v=$(grep -oE "Constant ${n}[0-9]$" "$B/dump.txt" | awk '{print $2}')
    case $n in 10) w="gl_RayQueryCommittedIntersectionNoneEXT";; 20) w="gl_RayQueryCommittedIntersectionTriangleEXT";;
               30) w="gl_RayQueryCandidateIntersectionTriangleEXT";; 40) w="gl_RayQueryCandidateIntersectionAABBEXT";; esac
    echo "$w = $((v - n * 10))"
done
rm -rf "$B"
