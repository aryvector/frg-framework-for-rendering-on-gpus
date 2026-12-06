#!/usr/bin/env bash
# Lesson 130's offset-origin check against ports written other ways: bash ports.sh COURSE REFERENCE_APP > ports.out
# It needs the maintainer's files: REFERENCE_APP is reference_apps/lesson130 (the learner writes that shader, so the
# course has no copy); COURSE is the course, for shadertool and apps/lesson130/expected.spec. ports/ holds eight
# offset-origin ports written other ways and two shaders with no offset origin in use. For each: stage 3's three method
# checks, as RunApps runs them, and the frame against the reference app's.
set -u
D=$(cd "$(dirname "$0")" && pwd); C=$(cd "$1" && pwd); R=$(cd "$2" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/measure130.cpp" -o "$B/m130" -lvulkan -lshaderc -pthread 2> "$B/build.log" || { cat "$B/build.log" >&2; exit 1; }
for f in "$R/shader.comp" "$D"/ports/*.comp; do
    printf '%s: ' "$(basename "$f")"
    (cd "$C" && FRG_NO_RECORD=1 ./shadertool.sh "$f" --check "$C/apps/lesson130/expected.spec" --methods-only 2>&1) \
        | grep -E 'passing|FAILED' | sed 's/  */ /g; s/^ //' | tr '\n' ' '
    echo
done
"$B/m130" "$R" "$B" files "$D"/ports/*.comp 2> /dev/null | grep -v 'Loader Message'
rm -rf "$B"
