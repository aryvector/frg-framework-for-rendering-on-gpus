#!/usr/bin/env bash
# Lesson 136: how far each picture check's value moves when only the random numbers change. Each finished reference app
# (../answer, unmarked) built once against the reference framework, then run as RunApps runs it with --seed 1 to 20;
# each check region's mean and spread, as shadertool takes them ((r + g + b) / 3 / 255; the standard deviation over the
# region). bash seeds.sh > seeds.out
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=/tmp/work-0/seeds136
rm -rf "$WORK"; mkdir -p "$WORK"
source /opt/vulkan14/env.sh
stats() {   # $1 picture, then regions x0,y0,x1,y1
    python3 - "$@" <<'PY'
import sys
from PIL import Image
px = Image.open(sys.argv[1]).convert('RGB').load()
out = []
for r in sys.argv[2:]:
    x0, y0, x1, y1 = map(int, r.split(','))
    v = [sum(px[x, y]) / 765 for y in range(y0, y1) for x in range(x0, x1)]
    m = sum(v) / len(v); sd = (sum((a - m) ** 2 for a in v) / len(v)) ** 0.5
    out.append(f"{m:.4f} {sd:.4f}")
print(" | ".join(out))
PY
}
for app in a b; do
    d=$WORK/$app; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$app" "$d" > /dev/null
    cp /home/you/gpud-course/Apps/136$app/expected.spec "$d/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "$app does not build"; exit 1; }
    args=$(sed -n 's/^args[[:space:]]\{1,\}//p' "$d/expected.spec")
    regions=$(grep -o '^region [0-9]* [0-9]* [0-9]* [0-9]*' "$d/expected.spec" | awk '{print $2","$3","$4","$5}' | awk '!seen[$0]++' | tr '\n' ' ')
    echo "App $app: each region's mean and spread, in expected.spec's order: $regions"
    for s in $(seq 1 20) default; do
        o=$d/out-$s; mkdir -p "$o"
        seedarg=""; [[ $s != default ]] && seedarg="--seed $s"
        # shellcheck disable=SC2086
        flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$o" --output_image "$o/capture.png" $args $seedarg > "$o/log" 2>&1 \
            || { echo "  seed $s: the run failed"; continue; }
        # shellcheck disable=SC2086
        printf "  seed %-8s %s\n" "$s" "$(stats "$o/capture.png" $regions)"
    done
    rm -rf "$d/Build"
done
rm -rf "$WORK"
