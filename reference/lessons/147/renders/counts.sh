#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Counts the page and the READMEs quote: App A's classes as built (renders/reference-a.png, from appvariants.sh), in
# three variants' captures that appvariants.sh keeps, and with --step 0 and --step 0.6; App B with --step 0, its three
# panels compared. Each run as RunApps runs it (frgtools/refapp.sh, the reference framework), the extra option after
# the spec's args.  bash counts.sh > counts.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
WORK=/tmp/work-0/counts147
rm -rf "$WORK"; mkdir -p "$WORK"
python3 "$HERE/classes.py" "$HERE/reference-a.png" "$HERE/a04-truncated.png" "$HERE/a05-no-off-screen-test.png" \
    "$HERE/a06-position-from-corner.png"
run() {   # $1 app (a or b), $2 the step
    local d=$WORK/$1-$2
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$1" "$d" > /dev/null
    cp /home/you/gpud-course/Apps/147$1/expected.spec "$d/"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --step "$2" > "$d/refapp.log" 2>&1
    echo "147$1 --step $2: $(grep -o '[0-9]* of [0-9]* passing' "$d/refapp.log")"
    cp "$d/Output/RunApps/capture.png" "$WORK/147$1-step-$2.png"
    python3 "$HERE/classes.py" "$WORK/147$1-step-$2.png"
    rm -rf "$d"
}
run a 0
run a 0.6
run b 0
rm -rf "$WORK"
echo "counts exit 0"
