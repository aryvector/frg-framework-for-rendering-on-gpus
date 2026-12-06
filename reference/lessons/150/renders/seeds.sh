#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 150's two finished apps run with other seeds (--seed 1 to 10), as RunApps runs them, each checked against its
# spec: the checks' ranges must hold for other random numbers. bash seeds.sh > seeds.out 2>&1
# (BASE=folder: the working copies BASE/150a and BASE/150b in place of the answers and the course's specs.)
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=/tmp/work-0/seeds150
rm -rf "$WORK"; mkdir -p "$WORK"
for app in a b; do
    d=$WORK/150$app
    mkdir -p "$d"
    if [[ -n "${BASE:-}" ]]; then cp -r "$BASE/150$app/Source" "$d/"; else python3 /home/you/frgtools/unmark.py "$HERE/../answer/$app" "$d" > /dev/null; fi
    cp "${BASE:-/home/you/gpud-course/Apps}/150$app/expected.spec" "$d/"
    for seed in 1 2 3 4 5 6 7 8 9 10; do
        line=$(flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --seed $seed 2>&1 | grep -E "passing|exit code|Validation" | head -2 | tr -s ' ')
        echo "150$app --seed $seed:$line $(python3 "$HERE/regions.py" "$d/expected.spec" "$d/Output/RunApps/capture.png")"
    done
    rm -rf "$d/Build" "$d/Output"
done
rm -rf "$WORK"
echo "seeds exit 0"
