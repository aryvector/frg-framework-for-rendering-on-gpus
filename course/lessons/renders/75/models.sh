#!/usr/bin/env bash
# The two apps worked out on the CPU, against the reference captures appvariants.sh keeps (reference-a.png, frame 59;
# reference-b.png, frame 149, time 150): bash models.sh > models.out
D=$(cd "$(dirname "$0")" && pwd)
python3 "$D/modela.py" "$D/reference-a.png" 59
python3 "$D/modelb.py" "$D/reference-b.png" 150 /home/you/gpud-course/Apps/75b/expected.spec
# How finely the course's GPU places a point: its sub-pixel precision.
source /opt/vulkan14/env.sh
echo "the course's GPU: $(vulkaninfo 2>/dev/null | grep -m1 -o 'subPixelPrecisionBits *= *[0-9]*' | tr -s ' ')"
