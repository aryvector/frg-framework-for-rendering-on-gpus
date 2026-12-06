#!/usr/bin/env bash
# verify_specs.sh <course folder> [check name ...] — every spec check, from spec_checks.txt, on this machine's GPU.
# The Linux twin of VerifySpecs.bat: builds verify_specs.cpp with g++ and runs it with the course's shadertool.
# It replaced verify_all_specs.sh, retired on 28 September once this verifier passed 147 of 147 on Windows as well as Linux.
set -u
B=$(cd "$(dirname "$0")" && pwd)
[[ -n "${1:-}" && -f "$1/shadertool.sh" ]] || { echo "  usage: verify_specs.sh <course folder> [check name ...]"; exit 2; }
C=$(cd "$1" && pwd); shift
EXE=$(mktemp -d)/verify_specs
g++ -std=c++20 -O2 -w -I "$C/frg/include" -I "$C/frg/third_party" "$B/verify_specs.cpp" -o "$EXE" || { echo "  the verifier did not build"; exit 2; }
ST="${SHADERTOOL:-$C/shadertool.sh}"
export FRG_NO_RECORD=1
"$EXE" "$B" "$C" "$ST" "$@"
