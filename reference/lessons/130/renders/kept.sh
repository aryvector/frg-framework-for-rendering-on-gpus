#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 130: what the page says of a capture, kept. bash kept.sh FOLDER > kept.out 2>&1
#   1. Every check's value (shadertool --verbose) for the two reference apps and runs b05, b15, b16, b17 and b18,
#      and each of those captures compared with its app's reference, pixel for pixel.
#   2. Run b14 five times: is its picture the same each time?
#   3. The options the page and the READMEs say to try: App A with --bounces 0, 1 and 12, App B with --rays 1 and 256.
# FOLDER keeps every capture (not shipped: the lines below are what the page quotes).
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
K=$(mkdir -p "$1" && cd "$1" && pwd)
COURSE=/home/you/gpud-course
SPEC() { echo "$COURSE/Apps/130$1/expected.spec"; }
checks() {   # $1 capture, $2 app: every check's value, passed or not
    (cd "$COURSE" && ./shadertool.sh --check-image "$1" --spec "$(SPEC "$2")" --verbose) | grep -v '^$'
}
compare() {  # $1 capture, $2 reference: how many pixels differ, and the largest difference in any channel
    python3 -c "
from PIL import Image; import sys
a = Image.open(sys.argv[1]).convert('RGB'); b = Image.open(sys.argv[2]).convert('RGB')
pa, pb = a.load(), b.load(); n = 0; most = 0
for y in range(a.size[1]):
    for x in range(a.size[0]):
        d = max(abs(p - q) for p, q in zip(pa[x, y], pb[x, y])); n += d > 0; most = max(most, d)
print(f'    pixels unlike {sys.argv[3]}: {n} of {a.size[0] * a.size[1]}, the largest difference {most} of 255')" "$1" "$2" "$3"
}

echo "== 1. the references and five runs, every check's value"
KEEP=$K bash "$HERE/appvariants.sh" reference-a reference-b b05-same-numbers-everywhere b15-data-over-handle \
    b16-no-data-bytes b17-one-ray-type b18-bars-not-shared > /dev/null
for n in reference-a reference-b b05-same-numbers-everywhere b15-data-over-handle b16-no-data-bytes b17-one-ray-type b18-bars-not-shared; do
    app=${n:0:1}; [[ $n == reference-* ]] && app=${n: -1}
    echo "==== $n"
    checks "$K/$n.png" "$app"
    [[ $n == b* ]] && compare "$K/$n.png" "$K/reference-b.png" "reference-b"
done

echo "== 2. run b14, five times"
for i in 1 2 3 4 5; do
    KEEP=$K bash "$HERE/appvariants.sh" b14-data-in-lobe-records > /dev/null
    mv "$K/b14-data-in-lobe-records.png" "$K/b14-run$i.png"
    echo "==== b14, run $i"
    checks "$K/b14-run$i.png" b
    [[ $i -gt 1 ]] && compare "$K/b14-run$i.png" "$K/b14-run1.png" "run 1"
done

echo "== 3. the options to try"
try() {      # $1 app, $2 name, the rest the options
    local app=$1 name=$2; shift 2
    local d=$K/try-$name
    rm -rf "$d"; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$app" "$d" > /dev/null
    cp "$(SPEC "$app")" "$d/"
    echo "==== App ${app^^} $*"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" "$@" > "$d/refapp.log" 2>&1
    echo "    exit: $?"
    grep -hs "INFO  *\(Mirrors\|Neon\)  " "$d/Build/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//; s/^/    /'
    if [[ -f "$d/Output/RunApps/capture.png" ]]; then
        cp "$d/Output/RunApps/capture.png" "$K/try-$name.png"
        checks "$K/try-$name.png" "$app"
        compare "$K/try-$name.png" "$K/reference-$app.png" "reference-$app"
    fi
    rm -rf "$d"
}
try a bounces0 --bounces 0
try a bounces1 --bounces 1
try a bounces12 --bounces 12
try b rays1 --rays 1
try b rays256 --rays 256
