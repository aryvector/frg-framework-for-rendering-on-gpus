#!/usr/bin/env bash
# Lesson 143's two apps with other random numbers: each finished reference app (../answer, unmarked) built once against
# the reference framework (frgtools/refapp.sh), then run as RunApps runs it (the spec's args) with --seed 1 to 8 and
# with its default, 143; every region check's value in each run (regions.py). Then the default seed again with every
# value stored already rounded down to an 8-bit level, and rounded up, as a GPU may store a value that falls between
# two levels as either ("should round to nearest").  bash seeds.sh > seeds.out 2>&1
set -u
source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd)
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/seeds143
rm -rf "$WORK"; mkdir -p "$WORK"
for app in a b; do
    d=$WORK/$app
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$app" "$d" > /dev/null
    cp "$COURSE/Apps/143$app/expected.spec" "$d/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null || { echo "143$app did not build"; exit 1; }
    ARGS=$(sed -n 's/^args[[:space:]]\{1,\}//p' "$d/expected.spec" | head -1)
    echo "==== 143$app"
    for s in 143 $(seq 1 8); do
        # shellcheck disable=SC2086
        flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/Output" --output_image "$d/seed.png" $ARGS --seed $s > /dev/null 2>&1 \
            || { echo "seed $s: exit $?"; continue; }
        printf 'seed %3s  ' "$s"; python3 "$HERE/regions.py" "$d/expected.spec" "$d/seed.png"
    done
    shader=$(ls "$d"/Source/Shaders/glass.comp "$d"/Source/Shaders/paths.rgen 2>/dev/null)
    cp "$shader" "$WORK/shader.keep"
    for way in floor ceil; do
        # Every value the picture is given, rounded to a level first: the shader is compiled when the app runs.
        python3 - "$WORK/shader.keep" "$shader" "$way" <<'PY'
import sys
s = open(sys.argv[1]).read()
old = 'imageStore(picture, pixel, vec4(1.0 - exp(-light), 1.0));'
assert s.count(old) == 1
open(sys.argv[2], 'w').write(s.replace(old, 'imageStore(picture, pixel, vec4(%s((1.0 - exp(-light)) * 255.0) / 255.0, 1.0));' % sys.argv[3]))
PY
        # shellcheck disable=SC2086
        flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/Output" --output_image "$d/seed.png" $ARGS > /dev/null 2>&1 \
            || { echo "$way: exit $?"; continue; }
        printf '143 %-5s ' "$way"; python3 "$HERE/regions.py" "$d/expected.spec" "$d/seed.png"
    done
done
rm -rf "$WORK"
echo "seeds exit 0"
