#!/usr/bin/env bash
# fixvar.sh ID FILE...  : run FixIt ID with the reference engine and FILE(s) laid over the fixit folder (no bundle writes)
set -u
C=/home/you/gpud-course; H=/tmp/bundle; id=$1; shift
W=$(mktemp -d)
cp -r "$C" "$W/course"
cp -r "$H/engine_reference/include/." "$W/course/frg/include/"   # the layout verify_fixits.sh uses (22 November)
find "$W/course/frg/src" -name '*.cpp' -delete
cp "$H/engine_reference/refimpl.cpp" "$W/course/frg/src/Reference.cpp"
export FRG_PROGRESS_DIR="$W/progress"; mkdir -p "$FRG_PROGRESS_DIR/results"
for n in $(seq 1 200); do printf '{"kind":"engine","lesson":%d,"status":"pass"}' "$n" > "$FRG_PROGRESS_DIR/results/engine-$(printf %02d $n).json"; done
d=$(ls -d "$W/course/fixit/$id"-*/ | head -1)
for f in "$@"; do cp "$f" "$d/"; done
(cd "$W/course" && ./FixIt.sh "$id" 2>&1); echo "exit $?"
rm -rf "$W"
