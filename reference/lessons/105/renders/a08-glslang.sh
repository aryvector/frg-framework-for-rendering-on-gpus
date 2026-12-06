#!/usr/bin/env bash
# Run a08 (a discard in stipple.frag, variants/a08-discard.patch) through stage 3 alone, the shader check of Apps/105a's
# expected.spec, with each glslangValidator named: which of the two checks, "No discard" or "No demote", catches it.
#   bash a08-glslang.sh /usr/bin/glslangValidator /path/to/glslang-15.4.0 > a08-glslang.out 2>&1
# On the maintainer machine (23 November 2026): 15.1.0 installed; 15.4.0 the glslang of Ubuntu's
# glslang-tools_15.4.0-1_amd64.deb, unpacked with dpkg-deb -x (Lesson 10's renders/discard.sh says where from).
set -u
HERE=$(cd "$(dirname "$0")" && pwd); C=/home/you/gpud-course; W=$(mktemp -d)
step=$(sed -n 's/^Step: //p' "$HERE/variants/a08-discard.patch")   # none: the finished app
python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$W" $step > /dev/null
(cd "$W" && patch -s -p1 < "$HERE/variants/a08-discard.patch") || { echo "the patch does not apply"; exit 1; }
for g in "$@"; do
    mkdir -p "$W/bin"; ln -sf "$g" "$W/bin/glslangValidator"
    echo "==== $("$g" --version | head -1)"
    (cd "$C" && PATH="$W/bin:$PATH" ./shadertool.sh "$W/Source/Shaders/stipple.frag" --check "$C/Apps/105a/expected.spec" --methods-only 2>&1) \
        | grep -E "FAILED|passing|appears|does not"
done
rm -rf "$W"
