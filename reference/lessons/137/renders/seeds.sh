#!/usr/bin/env bash
# Lesson 137's two apps with other random numbers: each finished reference app (../answer, unmarked) built once against
# the reference framework (frgtools/refapp.sh), then run as RunApps runs it (the spec's args) with --seed 1 to 20 and
# with its default, 137; every region check's value in each run (regions.py).  bash seeds.sh > seeds.out 2>&1
set -u
source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd)
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/seeds137
rm -rf "$WORK"; mkdir -p "$WORK"
for app in a b; do
    d=$WORK/$app
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$app" "$d" > /dev/null
    cp "$COURSE/Apps/137$app/expected.spec" "$d/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null || { echo "137$app did not build"; exit 1; }
    ARGS=$(sed -n 's/^args[[:space:]]\{1,\}//p' "$d/expected.spec" | head -1)
    echo "==== 137$app"
    for s in 137 $(seq 1 20); do
        # shellcheck disable=SC2086
        flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/Output" --output_image "$d/seed.png" $ARGS --seed $s > /dev/null 2>&1 \
            || { echo "seed $s: exit $?"; continue; }
        printf 'seed %3s  ' "$s"; python3 "$HERE/regions.py" "$d/expected.spec" "$d/seed.png"
    done
done
rm -rf "$WORK"
echo "seeds exit 0"
