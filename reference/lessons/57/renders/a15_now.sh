#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 57, Step 9's run a15 again, with the framework as it is since 21 November (its frame loop no longer resets a
# fence after a failed submission, which gave appvariants.out's run of 13 November its vkResetFences "in use" error).
# The same patch, built and run as appvariants.sh runs it (frgtools/refapp.sh).  bash a15_now.sh > a15_now.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
d=/tmp/work-0/l57a15now; rm -rf "$d"; mkdir -p "$d"
echo "validation layer: $(grep -o '"api_version": "[0-9.]*"' /opt/vulkan14/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json) (/opt/vulkan14, which refapp.sh loads)"
python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$d" > /dev/null
cp /home/you/gpud-course/Apps/57a/expected.spec "$d/"
echo "==== a15-sky-not-general"
sed -n '1,2p' "$HERE/variants/a15-sky-not-general.patch"
(cd "$d" && patch -s -p1 < "$HERE/variants/a15-sky-not-general.patch") || { echo "the patch does not apply"; exit 1; }
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 | sed "s|$d/||g" | grep -v '^$'
echo "exit: ${PIPESTATUS[0]}"
echo "the layer's messages in the app's log:"
grep -E 'ERROR +Validation' "$d/Build/run.log" | sed 's/^[0-9:.]* *//; s/ *refimpl\.cpp:[0-9]*$//'
rm -rf "$d"
