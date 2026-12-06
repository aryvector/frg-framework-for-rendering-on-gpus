#!/usr/bin/env bash
# Lesson 81, Steps 7 and 9: what GCC says of a definition without its declaration's noexcept, and of a default
# argument given twice:  bash gcc.sh > gcc.out
D=$(cd "$(dirname "$0")" && pwd); cd "$D"
g++ --version | head -1
for f in gcc_noexcept.cpp gcc_defarg.cpp; do
    echo "== g++ -std=c++20 -fsyntax-only $f"
    g++ -std=c++20 -fsyntax-only "$f" 2>&1; echo "exit $?"
done
