#!/usr/bin/env bash
# Every shipped header, every module umbrella and Frg.hpp compiles on its own, with g++ and clang++
# (-std=c++20 -Wall -Wextra), with the reference template headers laid over (so the bodies a learner writes exist).
# Usage: check_headers_standalone.sh <course root>      prints one line per warning or failure, then a count.
set -u
C=$1; H=$(cd "$(dirname "$0")/.." && pwd); W=$(mktemp -d)
cp -r "$C/frg/include" "$W/inc"; cp -r "$H/engine_reference/include/." "$W/inc/"
one() { local h=$1 c; for c in g++ clang++; do
    echo "#include <$h>" | $c -std=c++20 -Wall -Wextra -fsyntax-only -I "$W/inc" -I "$C/frg/third_party" -x c++ - 2>&1 | grep -E "warning:|error:" | sed "s#^#$c $h: #" | head -2
  done; }
export -f one; export W C   # C too: one() runs in a child bash, and names frg/third_party through it
(cd "$W/inc" && ls */*.hpp *.hpp) | xargs -P 8 -I{} bash -c 'one {}' > "$W/out.txt"
n=$(cd "$W/inc" && ls */*.hpp *.hpp | wc -l)
cat "$W/out.txt"; echo "  headers standalone: $n headers, $(wc -l < "$W/out.txt") warning or error lines"
rm -rf "$W"
