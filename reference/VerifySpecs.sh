#!/usr/bin/env bash
# VerifySpecs.sh <course folder> [check name ...]
#
# Every spec check in the course on this machine's GPU: verify_specs.cpp runs the checks listed in spec_checks.txt -
# shadertool renders, method checks, and the images the measuring programs make. The Linux twin of VerifySpecs.bat, called
# by VerifyLinux.sh --references (test 24); runs on its own too. Exit code 0 only if every check passed.
bundle=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
if [[ ! -x ${1:-}/shadertool.sh ]]; then echo "  usage: VerifySpecs.sh <course folder> [check name ...]"; exit 2; fi
course=$(cd "$1" && pwd); shift
. "$course/frg/EngineEnv.sh"
frg_find_compiler && frg_find_vulkan || exit 2
export FRG_NO_RECORD=1      # the maintainer's runs record nothing in the course's progress
work=$(mktemp -d); trap 'rm -r "${work:?}"' EXIT
echo "  building the verifier ..."
if ! "$FRG_CXX" -std=c++20 -O2 -I"$course/frg/include" -isystem "$course/frg/third_party" "${FRG_VK[@]}" "$bundle/verify_specs.cpp" -o "$work/verify_specs" "${FRG_LINK[@]}" > "$work/build.log" 2>&1; then
    echo "  The verifier did not build. The compiler said:"
    cat "$work/build.log"
    exit 2
fi
echo "  running every spec check ..."
"$work/verify_specs" "$bundle" "$course" "$course/shadertool.sh" "$@"
