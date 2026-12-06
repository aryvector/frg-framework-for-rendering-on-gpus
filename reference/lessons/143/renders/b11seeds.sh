#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 143, App B, run b11 (the balls' boxes 60% of their size) with other random numbers, as seeds.sh runs the
# finished apps: built once (frgtools/refapp.sh), run as RunApps runs it with --seed 1 to 8 and its default, 143, then
# with every value stored rounded down to an 8-bit level, and rounded up; every region check's value (regions.py). The
# white ball's lower half alone cannot catch b11 when a GPU rounds up; the ball's top edge does.
#   bash b11seeds.sh > b11seeds.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
COURSE=/home/you/gpud-course
d=/tmp/work-0/b11seeds143
rm -rf "$d"; mkdir -p "$d"
python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$d" > /dev/null
cp "$COURSE/Apps/143b/expected.spec" "$d/"
(cd "$d" && patch -s -p1 < "$HERE/variants/b11-boxes-small.patch") || { echo "the patch does not apply"; exit 1; }
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null || { echo "b11 did not build"; exit 1; }
ARGS=$(sed -n 's/^args[[:space:]]\{1,\}//p' "$d/expected.spec" | head -1)
echo "==== b11-boxes-small"
for s in 143 $(seq 1 8); do
    # shellcheck disable=SC2086
    flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/Output" --output_image "$d/seed.png" $ARGS --seed $s > /dev/null 2>&1 \
        || { echo "seed $s: exit $?"; continue; }
    printf 'seed %3s  ' "$s"; python3 "$HERE/regions.py" "$d/expected.spec" "$d/seed.png"
done
shader="$d/Source/Shaders/paths.rgen"
cp "$shader" "$d/shader.keep"
for way in floor ceil; do
    python3 - "$d/shader.keep" "$shader" "$way" <<'PY'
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
    (cd "$COURSE" && ./shadertool.sh --check-image "$d/seed.png" --spec "$d/expected.spec") | grep -E 'passing'
done
echo "b11seeds exit 0"
