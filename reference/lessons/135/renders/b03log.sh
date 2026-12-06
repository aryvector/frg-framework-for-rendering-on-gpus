#!/usr/bin/env bash
# Run b03 (the pipeline made for one sample, the images for four) again, as appvariants.sh runs it, and keep what its
# own log says that appvariants.out does not: refapp.sh shows only the first 10 ERROR lines and the spec text of the
# last, so here every VUID the layer named, how often, and the spec text of each.
#   bash b03log.sh > b03log.out
set -u
HERE=$(cd "$(dirname "$0")" && pwd); C=/home/you/gpud-course
d=$(mktemp -d)
python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$d" > /dev/null
cp "$C/Apps/135b/expected.spec" "$d/"
(cd "$d" && patch -s -p1 < "$HERE/variants/b03-pipeline-one-sample.patch")
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" > /dev/null 2>&1
echo "exit: $?"
L=$d/Build/run.log
echo "layer errors the run counted:"; grep -o 'The validation layer reported [0-9]* error(s)' "$L"
echo "ERROR lines in its log, by attachment:"
grep -c 'ERROR .*pColorAttachments\[0\].imageView was created with an image sample count' "$L"
grep -c 'ERROR .*pDepthAttachment->imageView was created with an image sample count' "$L"
echo "every VUID named, with how often:"
grep -o 'VUID-[A-Za-z0-9_-]*' "$L" | sort | uniq -c
echo "the spec text of each, once:"
grep -o 'The Vulkan spec states: .*' "$L" | sort -u
rm -rf "$d"
