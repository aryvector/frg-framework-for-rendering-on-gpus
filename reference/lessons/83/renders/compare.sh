#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 83: what the picture did in the runs that stop at stage 4 or pass, which appvariants.out does not show.
# Each app as it is, then each named mistake (variants/NAME.patch), built and run as RunApps does (frgtools/refapp.sh);
# the capture the run wrote is compared with the reference app's capture of this same run of the script, pixel by pixel
# (compare.py). The framework's messenger returns VK_FALSE: the layer reports, the call still reaches the driver, and
# the frame is captured before the framework counts the layer's errors and ends the run. For a run that stopped at
# stage 4 the capture is then checked against expected.spec as stage 5 would have checked it.
#   bash compare.sh > compare.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/compare83
rm -rf "$WORK"; mkdir -p "$WORK"
vulkaninfo 2>/dev/null | grep -m1 "deviceName" | sed 's/^\s*//; s/  */ /g'
vulkaninfo 2>/dev/null | grep -m1 -A1 "VK_LAYER_KHRONOS_validation" | head -1 | sed 's/^ *//'

build() {   # $1 name, $2 app (a or b), $3 patch or empty: the app's folder in $d, run once by refapp.sh
    d=$WORK/$1
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/83$2/expected.spec" "$d/"
    echo "==== $1"
    if [[ -n "$3" ]]; then
        sed -n '1,2p' "$3"
        (cd "$d" && patch -s -p1 < "$3") || { echo "the patch does not apply"; return 1; }
    fi
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" > "$d/refapp.log" 2>&1
    local rc=$?
    echo "refapp.sh: exit $rc; $(grep -E '^\[[0-9]/5\]' "$d/refapp.log" | tail -1)$(grep -oE '[0-9]+ of [0-9]+ passing|The validation layer reported [0-9]+ error\(s\)|^ *exit code [0-9]+' "$d/refapp.log" | sed 's/^ */; /' | awk '!seen[$0]++' | tr -d '\n')"
}
again() {   # $1 frames: the app of $d run once more with that many frames, its capture in $d/frames$1.png, checked
    flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/out$1" --output_image "$d/frames$1.png" --frames "$1" > "$d/run$1.log" 2>&1
    echo "--frames $1: exit code $?"
    (cd "$COURSE" && ./shadertool.sh --check-image "$d/frames$1.png" --spec "$d/expected.spec" | grep -E "passing|FAILED")
}

build reference-a a ""
grep -h -o "validation o[nf]*" "$d/Build/run.log" | head -1
echo "against renders/reference-a.png: $(python3 "$HERE/compare.py" diff "$HERE/reference-a.png" "$WORK/reference-a/Output/RunApps/capture.png")"
python3 "$HERE/compare.py" bars "$WORK/reference-a/Output/RunApps/capture.png"
again 1
echo "one frame against two: $(python3 "$HERE/compare.py" diff "$WORK/reference-a/Output/RunApps/capture.png" "$WORK/reference-a/frames1.png")"
rm -f "$d/Build/app"

build reference-b b ""
grep -h "drawing with" "$d/Build/run.log" | sed 's/^[0-9:.]* *[A-Z]* *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
echo "against renders/reference-b.png: $(python3 "$HERE/compare.py" diff "$HERE/reference-b.png" "$WORK/reference-b/Output/RunApps/capture.png")"
rm -f "$d/Build/app"

for name in a03-counts-not-reset a07-no-barrier-before-draws a08-barrier-indirect-only a09-no-barrier-after-fills \
            a10-one-call-of-three b02-stride-16 b06-far-first b11-opengl-depth b13-pipeline-one-sample b14-depth-one-sample; do
    app=${name:0:1}
    build "$name" "$app" "$HERE/variants/$name.patch" || continue
    if [[ -f "$d/Output/RunApps/capture.png" ]]; then
        echo "against reference-$app: $(python3 "$HERE/compare.py" diff "$WORK/reference-$app/Output/RunApps/capture.png" "$d/Output/RunApps/capture.png")"
        if ! grep -q '^\[5/5\]' "$d/refapp.log"; then   # stopped at stage 4: what stage 5 would have said of the capture
            echo "the capture against expected.spec:$(cd "$COURSE" && ./shadertool.sh --check-image "$d/Output/RunApps/capture.png" --spec "$d/expected.spec" | grep -E "passing|FAILED" | sed 's/   Add --verbose.*//; s/^ *FAILED */ FAILED: /; s/^ *\([0-9]\)/ \1/' | tr '\n' ';' | sed 's/;$//')"
        fi
    else
        echo "no capture was written"
    fi
    if [[ $name == a03-* ]]; then
        python3 "$HERE/compare.py" bars "$d/Output/RunApps/capture.png"
        again 1
        echo "one frame against the reference's one frame: $(python3 "$HERE/compare.py" diff "$WORK/reference-a/frames1.png" "$d/frames1.png")"
    fi
    rm -f "$d/Build/app"
done
