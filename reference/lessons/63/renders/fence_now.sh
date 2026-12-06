#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 63, Step 7's table: the runs whose appvariants.out (13 November) ends on a vkResetFences "in use" error, made
# again with the framework as it is since 21 November (its frame loop no longer resets a fence after a failed
# submission). The same patches, built and run as appvariants.sh runs them (frgtools/refapp.sh).
# bash fence_now.sh > fence_now.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
echo "validation layer: $(grep -o '"api_version": "[0-9.]*"' /opt/vulkan14/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json) (/opt/vulkan14, which refapp.sh loads)"
for name in a17-mosaic-not-general b17-target-not-attachment; do
    app=${name:0:1}; d=/tmp/work-0/l63fencenow/$name; rm -rf "$d"; mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/$app" "$d" > /dev/null
    cp /home/you/gpud-course/Apps/63$app/expected.spec "$d/"
    echo "==== $name"
    sed -n '1,2p' "$HERE/variants/$name.patch"
    (cd "$d" && patch -s -p1 < "$HERE/variants/$name.patch") || { echo "the patch does not apply"; continue; }
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 | sed "s|$d/||g" \
        | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' | grep -v '^$'
    echo "exit: ${PIPESTATUS[0]}"
    echo "the layer's messages in the app's log:"
    grep -E 'ERROR +Validation' "$d/Build/run.log" | sed 's/^[0-9:.]* *//; s/ *refimpl\.cpp:[0-9]*$//'
    rm -rf "$d"
done
