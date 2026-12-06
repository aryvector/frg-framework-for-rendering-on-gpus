#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# The two apps' pictures worked out on the CPU (model64a.py, model64b.py), compared with the captures appvariants.sh
# keeps of the reference apps, at subgroups of 8 and of 4.
#   bash models.sh > models.out
set -u
cd "$(dirname "$0")"
python3 model64a.py reference-a.png 120 64
python3 model64a.py reference-a-at-subgroups-of-4.png 120 64
python3 model64b.py reference-b.png 64
python3 model64b.py reference-b-at-subgroups-of-4.png 64
