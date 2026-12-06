#!/usr/bin/env bash
# Proves every testing lesson's judge does what its page says. Maintainer only: the answers are the reference tests.
#   verify_judges.sh <course root> [lesson ...]
# For each: a copy of the course with the reference engine as "your" engine (every lesson recorded as passed); then
# JudgeTests with MyTests.cpp as shipped must NOT pass, and with lessons/<N>/answer/MyTests.cpp it must pass.
# The two outputs are kept as lessons/<N>/judge/shipped.txt and answer.txt: the page shows them.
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
LS=("$@"); [[ ${#LS[@]} -eq 0 ]] && LS=($(cd "$C/testing" && ls -d */ | cut -d- -f1))
bad=0; good=0
for n in "${LS[@]}"; do
    d=$(ls -d "$W/course/testing/$n"-*/ | head -1); d=${d%/}
    (cd "$W/course" && ./JudgeTests.sh "$n" > "$W/$n.shipped" 2>&1); a=$?
    cp "$H/lessons/$n/answer/MyTests.cpp" "$d/MyTests.cpp"
    (cd "$W/course" && ./JudgeTests.sh "$n" > "$W/$n.answer" 2>&1); b=$?
    mkdir -p "$H/lessons/$n/judge"; cp "$W/$n.shipped" "$H/lessons/$n/judge/shipped.txt"; cp "$W/$n.answer" "$H/lessons/$n/judge/answer.txt"
    if [[ $a -eq 1 && $b -eq 0 ]]; then good=$((good+1)); echo "  ok      $n   shipped: not passing; answer: PASS"
    else bad=$((bad+1)); echo "  FAILED  $n   shipped exit $a (want 1), answer exit $b (want 0)"; fi
done
echo "  testing lessons verified: $good, faults: $bad"
rm -rf "$W"
[[ $bad -eq 0 ]]
