#!/usr/bin/env bash
# check_spec_or.sh <course folder> [glslangValidator ...]: shadertool's "requires A or B" / "forbids A or B" spec lines
# (added 23 November 2026 for discard, which is OpTerminateInvocation with glslang up to 15.3 and OpDemoteToHelperInvocation
# from 15.4 when the target is Vulkan 1.3), checked with each glslangValidator given (default: the one on PATH).
# Each case has the exit code it must give; --strict also makes a validation error fail, so a discard from glslang 15.4
# passing proves shadertool's device has shaderDemoteToHelperInvocation. Prints one line per case; exit 0 when all hold.
set -u
[[ -n "${1:-}" && -x "$1/shadertool.sh" ]] || { echo "usage: check_spec_or.sh <course folder> [glslangValidator ...]"; exit 2; }
ST="$(cd "$1" && pwd)/shadertool.sh"; shift
[[ $# -gt 0 ]] || set -- "$(command -v glslangValidator)"
W=$(mktemp -d); cd "$W"
printf '#version 450\nlayout(location = 0) in vec2 v_uv;\nlayout(location = 0) out vec4 colour;\nvoid main() { if (v_uv.x < 0.5) discard; colour = vec4(1.0); }\n' > cut.frag
printf '#version 450\nlayout(location = 0) in vec2 v_uv;\nlayout(location = 0) out vec4 colour;\nvoid main() { colour = vec4(v_uv, 0.0, 1.0); }\n' > plain.frag
printf 'lesson T or\nrender size 64 64\nrequires OpTerminateInvocation or OpDemoteToHelperInvocation\ntitle discards\n' > req.spec
printf 'lesson T or\nrender size 64 64\nforbids OpTerminateInvocation or OpDemoteToHelperInvocation\ntitle never discards\n' > forb.spec
printf 'lesson T or\nrender size 64 64\nrequires OpTerminateInvocation OpDemoteToHelperInvocation\ntitle bad\n' > bad1.spec
printf 'lesson T or\nrender size 64 64\nrequires OpTerminateInvocation or OpNoSuch\ntitle bad\n' > bad2.spec
printf 'lesson T or\nrender size 64 64\nrequires OpTerminateInvocation or\ntitle bad\n' > bad3.spec
bad=0
case_() {   # expected exit, label, glslang folder, shadertool arguments...
    local want=$1 label=$2 dir=$3; shift 3
    local said; said=$(PATH="$dir:$PATH" "$ST" "$@" --headless --strict 2>&1); local got=$?
    local line; line=$(grep -E "does not|appears|spec error|ERROR" <<< "$said" | head -1 | sed 's/^ *//')
    if [[ $got == "$want" ]]; then echo "  ok      $label: exit $got  $line"; else echo "  WRONG   $label: exit $got, expected $want  $line"; bad=1; fi
}
for g in "$@"; do
    mkdir -p "$W/bin"; ln -sf "$g" "$W/bin/glslangValidator"
    echo "glslangValidator: $("$g" --version | head -1)"
    case_ 0 "discard, requires either" "$W/bin" cut.frag --check req.spec
    case_ 1 "no discard, requires either" "$W/bin" plain.frag --check req.spec
    case_ 1 "discard, forbids both" "$W/bin" cut.frag --check forb.spec
    case_ 0 "no discard, forbids both" "$W/bin" plain.frag --check forb.spec
done
case_ 2 "two names without or" "" plain.frag --check bad1.spec
case_ 2 "an unknown name after or" "" plain.frag --check bad2.spec
case_ 2 "or with nothing after it" "" plain.frag --check bad3.spec
rm -rf "$W"
exit $bad
