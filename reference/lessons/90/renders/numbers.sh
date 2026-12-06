#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 90: numbers the page and the READMEs quote of the two finished reference apps, beyond what RunApps prints.
#   bash numbers.sh > numbers.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
W=/tmp/work-0/numbers90; rm -rf "$W"
for x in a b; do
    d=$W/$x; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "90$x did not build"; exit 1; }
done
run() {   # $1 app, then its options: runs it and prints its exit code
    local d=$W/$1; shift
    rm -rf "$d/out"
    flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/out" --output_image "$d/out/capture.png" "$@" > "$d/run.log" 2>&1
    echo "  exit code $?; $(grep -o 'validation o[nf]*' "$d/run.log" | head -1); lines of ERROR or hazard in the log: $(grep -c -E ' ERROR |SYNC-HAZARD|hazard detected' "$d/run.log")"
}
echo "the validation layer of these runs: $(vulkaninfo --summary 2>/dev/null | grep VK_LAYER_KHRONOS_validation | tr -s ' ')"
echo "App A, the map with the defaults, cell by cell:"
run a; python3 "$HERE/map_a.py" "$W/a/out/capture.png" --cells
for pan in 0.6 -0.8; do
    echo "App A, --pan $pan:"; run a --pan $pan; python3 "$HERE/map_a.py" "$W/a/out/capture.png"
done
echo "App A, --turn 60:"; run a --turn 60; python3 "$HERE/map_a.py" "$W/a/out/capture.png"
echo "App B, frame 0 (--frames 1):"
run b --frames 1; python3 "$HERE/regions.py" "$W/b/out/capture.png" 0,416,512,512 0,464,512,512 64,272,256,320
echo "App B, frame 10 (--frames 11):"
run b --frames 11; python3 "$HERE/regions.py" "$W/b/out/capture.png" 0,416,512,512 0,464,512,512 64,272,256,320
grep -h "Meadow .* a launch of" "$W/b/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//; s/^/  /'
echo "App B, still air, frame 10 (--frames 11 --strength 0):"
run b --frames 11 --strength 0; python3 "$HERE/regions.py" "$W/b/out/capture.png" 0,416,512,512 0,464,512,512 64,272,256,320
echo "App B, --strength 2 --direction 100 (--frames 11):"
run b --frames 11 --strength 2 --direction 100; python3 "$HERE/regions.py" "$W/b/out/capture.png" 0,416,512,512
echo "App B, --frames 40 --capture_frame 25:"
run b --frames 40 --capture_frame 25; python3 "$HERE/regions.py" "$W/b/out/capture.png" 0,416,512,512
echo "What one mesh workgroup may write, and how many task workgroups an axis of a launch holds, on the course's GPU (vulkaninfo):"
vulkaninfo 2>/dev/null | grep -E "maxMeshOutputVertices|maxMeshOutputPrimitives" | sed 's/^[[:space:]]*/  /'
vulkaninfo 2>/dev/null | grep -A3 "maxTaskWorkGroupCount" | tr -s '\t\n' ' ' | sed 's/^ */  /; s/$/\n/'
rm -rf "$W"
