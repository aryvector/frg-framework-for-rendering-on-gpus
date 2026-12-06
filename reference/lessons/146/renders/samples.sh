#!/usr/bin/env bash
# Lesson 146, App A with more shadow rays: the finished reference app (../answer, unmarked) built once against the
# reference framework (frgtools/refapp.sh), run as RunApps runs it with --samples 4, 64 and 256; every region check's
# value in each run (regions.py).  bash samples.sh > samples.out 2>&1
set -u
source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd)
COURSE=/home/you/gpud-course
d=/tmp/work-0/samples146
rm -rf "$d"; mkdir -p "$d"
python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$d" > /dev/null
cp "$COURSE/Apps/146a/expected.spec" "$d/"
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null || { echo "146a did not build"; exit 1; }
ARGS=$(sed -n 's/^args[[:space:]]\{1,\}//p' "$d/expected.spec" | head -1)
for n in 4 64 256; do
    # shellcheck disable=SC2086
    flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/Output" --output_image "$d/s.png" $ARGS --samples $n > /dev/null 2>&1 \
        || { echo "samples $n: exit $?"; continue; }
    printf 'samples %3s  ' "$n"; python3 "$HERE/regions.py" "$d/expected.spec" "$d/s.png"
done
rm -rf "$d"
echo "samples exit 0"
