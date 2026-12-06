#!/usr/bin/env bash
# answer_tree.sh COURSE OUT FILE — copies an answer source, .../answer/src/<Module>/X.cpp, to OUT/src/<Module>/X.cpp beside a
# copy of the course's frg/src/<Module>/Pch.hpp (the answer's first line includes "Pch.hpp"), and prints the copy's path.
# Measurement scripts compile answers through it: two answers of different modules in one g++ command each find their own
# module's Pch.hpp, which one -iquote directory could not give them.
set -eu
C=$1; OUT=$2; F=$3; M=$(basename "$(dirname "$F")")
[[ -f "$C/frg/src/$M/Pch.hpp" ]] || { echo "answer_tree.sh: no $C/frg/src/$M/Pch.hpp for $F" >&2; exit 1; }
mkdir -p "$OUT/src/$M" "$OUT/src/Core"; cp "$C/frg/src/$M/Pch.hpp" "$OUT/src/$M/Pch.hpp"; cp "$F" "$OUT/src/$M/"
cp "$C/frg/src/Core/Macros.hpp" "$OUT/src/Core/Macros.hpp"   # every Pch.hpp includes it (the engine's macros)
echo "$OUT/src/$M/$(basename "$F")"
