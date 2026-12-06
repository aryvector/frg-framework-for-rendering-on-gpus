#!/usr/bin/env bash
# Lesson 141's two apps with other random numbers: each finished reference app (../answer, unmarked) built once against
# the reference framework (frgtools/refapp.sh), then run as RunApps runs it (the spec's args) with --seed 1 to 20 and
# with its default, 141; every region check's value in each run (regions.py). Then the default seed again with every
# pixel stored already rounded down to an 8-bit level, and rounded up, as a GPU may store a value that falls between
# two levels as either ("should round to nearest").  bash seeds.sh > seeds.out 2>&1
set -u
source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd)
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/seeds141
rm -rf "$WORK"; mkdir -p "$WORK"
for app in a b; do
    d=$WORK/$app
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$app" "$d" > /dev/null
    cp "$COURSE/Apps/141$app/expected.spec" "$d/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null || { echo "141$app did not build"; exit 1; }
    ARGS=$(sed -n 's/^args[[:space:]]\{1,\}//p' "$d/expected.spec" | head -1)
    echo "==== 141$app"
    for s in 141 $(seq 1 20); do
        # shellcheck disable=SC2086
        flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/Output" --output_image "$d/seed.png" $ARGS --seed $s > /dev/null 2>&1 \
            || { echo "seed $s: exit $?"; continue; }
        printf 'seed %3s  ' "$s"; python3 "$HERE/regions.py" "$d/expected.spec" "$d/seed.png"
    done
    shader=$(ls "$d"/Source/Shaders/*.comp)
    cp "$shader" "$WORK/shader.keep"
    for way in floor ceil; do
        # The picture's store, its value rounded to a level first: the shader is compiled when the app runs.
        python3 - "$WORK/shader.keep" "$shader" "$way" <<'PY'
import re, sys
s = open(sys.argv[1]).read()
s, n = re.subn(r'imageStore\(picture, pixel, vec4\((clamp\(estimate, 0\.0, 1\.0\)|min\(shown, vec3\(1\.0\)\)), 1\.0\)\);',
               lambda m: 'imageStore(picture, pixel, vec4(%s(%s * 255.0) / 255.0, 1.0));' % (sys.argv[3], m.group(1)), s)
assert n == 1, n
open(sys.argv[2], 'w').write(s)
PY
        # shellcheck disable=SC2086
        flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/Output" --output_image "$d/seed.png" $ARGS > /dev/null 2>&1 \
            || { echo "$way: exit $?"; continue; }
        printf '141 %-5s ' "$way"; python3 "$HERE/regions.py" "$d/expected.spec" "$d/seed.png"
    done
done
rm -rf "$WORK"
echo "seeds exit 0"
