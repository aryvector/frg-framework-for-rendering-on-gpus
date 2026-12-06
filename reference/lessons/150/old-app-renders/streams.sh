#!/usr/bin/env bash
# Lesson 150's streams: how far each check's value moves when only the random numbers change.
# bash streams.sh COURSE SHADERS > streams.out (COURSE and SHADERS as for make.sh).
# Needs the maintainer's files (the reference app, and Lessons 134, 55 and 149's answers); a learner's course does not
# have them.
set -eu
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 -I "$1/frg/include" "$D/measure150.cpp" "$(bash /tmp/bundle/tools/answer_tree.sh "$1" "$B" "$D/../../134/answer/src/PathTracing/PathTracer.cpp")" "$(bash /tmp/bundle/tools/answer_tree.sh "$1" "$B" "$D/../../55/answer/src/Pipelines/Compute.cpp")" \
    "$(bash /tmp/bundle/tools/answer_tree.sh "$1" "$B" "$D/../../149/answer/src/PathTracing/ReservoirValidation.cpp")" -o "$B/m150" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
"$B/m150" "$2" "$B" streams 2> "$B/words" | grep -v 'Loader Message'
grep -v 'Loader Message' "$B/words" >&2 || true
rm -rf "$B"
