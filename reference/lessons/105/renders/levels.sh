#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# App B's grass levels, as the finished reference app logs them: each level's size and mean alpha (Step 14).
#   bash levels.sh > levels.out
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
D=/tmp/work-0/levels105; rm -rf "$D"
python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$D" > /dev/null
cp /home/you/gpud-course/Apps/105b/expected.spec "$D/"
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$D" > "$D/refapp.txt" 2>&1
echo "refapp exit: $?"
grep -h "Meadow .* level " "$D/Build/run.log" | sed 's/^[0-9:.]* *INFO *//; s/ *[A-Za-z]*\.cpp:[0-9]*$//'
rm -rf "$D"
