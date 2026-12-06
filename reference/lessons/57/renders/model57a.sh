#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# App A's README checked against the finished app: model57a.py works the picture out on the CPU from the README's rules
# alone (numpy), and compares it with the app's capture, pixel by pixel, at the defaults and at two other settings.
#   bash model57a.sh > model57a.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
d=/tmp/work-0/model57a; rm -rf "$d"; mkdir -p "$d"
python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$d" > /dev/null
cp /home/you/gpud-course/Apps/57a/expected.spec "$d/"
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "57a did not build"; exit 1; }
for opts in "57 12 4" "3 30 4" "57 12 0"; do
    set -- $opts
    flock /tmp/work-0/app.lock "$d/Build/app" --seed $1 --stars $2 --glow $3 --output_folder "$d/out" \
        --output_image "$d/out/capture.png" > "$d/run.log" 2>&1 || { echo "the app failed: --seed $1 --stars $2 --glow $3"; continue; }
    echo "--seed $1 --stars $2 --glow $3:"
    python3 "$HERE/model57a.py" "$d/out/capture.png" $1 $2 $3 | sed 's/^/  /'
done
