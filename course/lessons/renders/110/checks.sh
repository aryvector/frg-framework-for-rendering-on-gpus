#!/usr/bin/env bash
# Lesson 110's two small compiler checks:  bash checks.sh COURSE > checks.out
#   Step 7's hint: which compilers warn of a missing case (wswitch.cpp), with TestEngine.sh's warning flags (none) and
#   with -Wall.   Step 8's stable-sort rule: which of the test's two inputs catches std::sort (stable.cpp).
set -u
C=$1; D=$(cd "$(dirname "$0")" && pwd); cd "$D"; B=$(mktemp -d)
g++ --version | head -1
clang++ --version | head -1
for cmd in "g++ -std=c++20" "g++ -std=c++20 -Wall" "clang++ -std=c++20" "clang++ -std=c++20 -Wall"; do
    echo "== $cmd -fsyntax-only wswitch.cpp"
    $cmd -I "$C/frg/include" -fsyntax-only wswitch.cpp 2>&1 | grep -E 'warning|error' || echo "(no warning)"
done
echo "== g++ -std=c++20 -Wall stable.cpp, run"
g++ -std=c++20 -Wall -I "$C/frg/include" stable.cpp -o "$B/stable" 2>&1 && "$B/stable"
rm -rf "$B"
