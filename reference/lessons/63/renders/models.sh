#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 63: each app's picture worked out on the CPU (model63a.py, model63b.py), compared with the reference app's
# capture that appvariants.sh keeps (reference-a.png, frame 3; reference-b.png).  bash models.sh > models.out
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
python3 -I "$HERE/model63a.py" "$HERE/reference-a.png" 3
python3 -I "$HERE/model63b.py" "$HERE/reference-b.png" 63
