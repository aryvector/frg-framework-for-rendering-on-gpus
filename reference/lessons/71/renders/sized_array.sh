#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 71, App A with variants/a27-tiles-sized-array.patch (its tiles declared float sum[256], the type of its shared
# float part[256]): what the validation layer says when the meter's shader module is made. appvariants.sh shows where
# RunApps stops; this prints the layer's words.  bash sized_array.sh > sized_array.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
d=/tmp/work-0/sized71; rm -rf "$d"; mkdir -p "$d"
python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$d" > /dev/null
cp /home/you/gpud-course/Apps/71a/expected.spec "$d/"
(cd "$d" && patch -s -p1 < "$HERE/variants/a27-tiles-sized-array.patch")
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" > /dev/null 2>&1
echo "exit code of refapp: $?"
echo "the shader compiler the app was linked with (refapp.sh links -lshaderc): $(dpkg-query -W -f='${Package} ${Version}' libshaderc1)"
awk '/^[0-9][0-9]:[0-9][0-9]:/ {show = ($2 == "ERROR" && $3 == "Validation")} show' "$d/Build/run.log" \
    | sed 's/^[0-9:.]* *ERROR *Validation *//; s/ *refimpl\.cpp:[0-9]*$//; s/^ *//' | fold -s -w 110 | sed 's/ *$//'
