#!/usr/bin/env bash
# Lesson 71: the same races on the course's GPU with its subgroups made 4 lanes wide (LP_NATIVE_VECTOR_WIDTH=128, and
# no shader cache, so that every shader is compiled again at that width; Lesson 62's width4.sh). The finished reference
# apps, each with every barrier in place and then with the race of --mistake tree (App A) or --mistake subject (App B);
# each capture checked against the app's expected.spec. It uses repeat.sh's builds, or builds them as repeat.sh does.
#   bash width4.sh > width4.out 2>&1
set -u
source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd)
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/repeat71
mkdir -p "$WORK"
for x in a b; do   # the finished apps, built as repeat.sh builds them, when repeat.sh's builds are gone
    [[ -x "$WORK/$x/Build/app" ]] && continue
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$WORK/$x" > /dev/null
    cp "$COURSE/Apps/71$x/expected.spec" "$WORK/$x/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$WORK/$x" --build-only > /dev/null || { echo "71$x did not build"; exit 1; }
done
once() {   # $1 app, $2 mistake
    local out=$WORK/w4-$1-$2
    rm -rf "$out"
    LP_NATIVE_VECTOR_WIDTH=128 MESA_SHADER_CACHE_DISABLE=true \
        flock /tmp/work-0/app.lock "$WORK/$1/Build/app" --mistake "$2" --output_folder "$out" > "$out.log" 2>&1
    echo "-- 71$1 --mistake $2, subgroups made 4 wide: exit code $?"
    grep -h 'subgroups of\| ring ' "$out.log" | sed 's/^[0-9:.]* *INFO *Lanterns *//; s/ *Lanterns\.cpp:[0-9]*$//; s/^/   /'
    local png
    png=$(ls "$out"/*_frame0000.png | head -1)
    (cd "$COURSE" && ./shadertool.sh --check-image "$png" --spec "$WORK/$1/expected.spec") \
        | awk '/pixel \(/ { line = $0; if ((getline more) > 0 && more !~ /^ *$/ && more !~ /Why this/) { sub(/^ */, " ", more); line = line more }; print line; next }
               /passing|FAILED/ { print }' \
        | sed 's/   Add --verbose.*//; s/^ */   /'   # a check's line wraps at about 70 columns: joined again
    cp "$png" "$HERE/width4-$1-$2.png"
}
once a none
once a tree
once b none
once b subject
