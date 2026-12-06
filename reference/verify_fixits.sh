#!/usr/bin/env bash
# Proves every fixit does what its page says. Maintainer only: the fixed files are answers.
#   verify_fixits.sh <course root> [id ...]
# For each fixit: a copy of the course with the reference engine as "your" engine (every lesson recorded as passed),
# then FixIt as shipped must NOT pass, and with this bundle's fixits/<id>/fixed/ laid over it, it must pass.
# The broken run's output is kept as fixits/<id>/broken.txt: the page shows that, and nothing else.
set -u
C=$(cd "$1" && pwd); shift
H=$(cd "$(dirname "$0")" && pwd)
W=$(mktemp -d)
cp -r "$C" "$W/course"
cp -r "$H/engine_reference/include/." "$W/course/frg/include/"
find "$W/course/frg/src" -name '*.cpp' -delete
cp "$H/engine_reference/refimpl.cpp" "$W/course/frg/src/Reference.cpp"
export FRG_PROGRESS_DIR="$W/progress"; mkdir -p "$FRG_PROGRESS_DIR/results"
for n in $(seq 1 200); do printf '{"kind":"engine","lesson":%d,"status":"pass"}' "$n" > "$FRG_PROGRESS_DIR/results/engine-$(printf %02d $n).json"; done
IDS=("$@"); [[ ${#IDS[@]} -eq 0 ]] && IDS=($(cd "$C/fixit" && ls -d */ | cut -d- -f1))
bad=0; good=0
for id in "${IDS[@]}"; do
    d=$(ls -d "$W/course/fixit/$id"-*/ | head -1); d=${d%/}
    (cd "$W/course" && ./FixIt.sh "$id" > "$W/$id.broken" 2>&1); a=$?
    cp -r "$H/fixits/$id/fixed/." "$d/"
    (cd "$W/course" && ./FixIt.sh "$id" > "$W/$id.fixed" 2>&1); b=$?
    mkdir -p "$H/fixits/$id"; cp "$W/$id.broken" "$H/fixits/$id/broken.txt"; cp "$W/$id.fixed" "$H/fixits/$id/fixed.txt"
    if [[ $a -eq 1 && $b -eq 0 ]]; then good=$((good+1)); echo "  ok      $id   broken: not passing; fixed: PASS"
    else bad=$((bad+1)); echo "  FAILED  $id   broken exit $a (want 1), fixed exit $b (want 0)"; fi
done
echo "  fixits verified: $good, faults: $bad"
rm -rf "$W"
[[ $bad -eq 0 ]]
