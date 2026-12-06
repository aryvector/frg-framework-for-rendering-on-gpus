#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# The options the page and the READMEs mention, on the finished apps: App B's --follow refused outside (0, 1], and the
# runs the page suggests trying (exit code, validation errors and hazards, the run's frames).
# bash options.sh > options.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
C=/home/you/gpud-course
W=/tmp/work-0/options75; rm -rf "$W"
echo "validation layer: $(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["layer"]["api_version"])' "$VK_LAYER_PATH/VkLayer_khronos_validation.json"), from $VK_LAYER_PATH"
for x in a b; do
    d=$W/$x; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$x" "$d" > /dev/null
    cp "$C/Apps/75$x/expected.spec" "$d/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "75$x did not build"; exit 1; }
done
run() {   # $1 app, then its options
    local x=$1; shift
    echo "==== 75$x $*"
    flock /tmp/work-0/app.lock "$W/$x/Build/app" "$@" --output_folder "$W/$x/out" > "$W/$x/run.log" 2>&1
    echo "exit code $?"
    grep -m1 "failed at step" "$W/$x/run.log" | sed 's/^[0-9:.]* *ERROR *[A-Za-z]* *//; s/  *(refimpl[^)]*)//; s/  [A-Za-z]*\.cpp:[0-9]*$//'
    # FRG logs the layer's errors as "ERROR  Validation ..."; layer 1.4.357 names a hazard "... hazard detected", 1.3.275 SYNC-HAZARD-...
    echo "validation errors and hazards: $(grep -c -E 'ERROR +Validation|Validation Error|SYNC-HAZARD|hazard detected' "$W/$x/run.log")"
}
run b --follow 2
run b --follow 0
run b --follow 0.2 --frames 150
run b --frames 600
run a --frames 400
run a --trail 2000 --frames 60
