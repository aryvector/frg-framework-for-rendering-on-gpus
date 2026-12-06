#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 107's App B with the buffer's address forced off a multiple of 16, as a GPU may give it. This GPU starts
# every such buffer on a multiple of 64, so the rounding of Step 13 always finds 0 bytes to skip; here the app is told
# its buffer starts SKEW bytes later than it does (the buffer made SKEW bytes larger, the address asked for plus SKEW,
# the write SKEW bytes further on), which puts the first multiple of 16 a few bytes in. The app as it is, SKEW 4 and
# 8; then, SKEW 4, the two mistakes the rounding is there for: the fireflies not rounded (variant b28: the shader
# reads at an address 4 past a multiple of 16), and written at byte 0 (b29).
#   bash offset.sh > offset.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
COURSE=/home/you/gpud-course
WORK=/tmp/work-0/offset107
rm -rf "$WORK"; mkdir -p "$WORK"

# The skew, edited into the finished app's MakeFireflies: python3 - FILE SKEW
SKEW_PY='
import sys
from pathlib import Path
f, skew = Path(sys.argv[1]), sys.argv[2]
t = f.read_text()
size = ".SetSize(sizeof(all) + 15u)"
asked = "fireflies_->DeviceAddress().MoveInto(first); !asked)\n        return asked;\n"
edits = [(size, size[:-1] + " + " + skew + "u)"),
         (asked, asked + "    first += " + skew + "u;   // offset.sh: the buffer as if it began " + skew + " bytes later\n"),
         # The write: the offset the app computed is from the address it was told, the buffer begins SKEW bytes before.
         ("std::span(all)), address_ - first);", "std::span(all)), address_ - first + " + skew + "u);"),
         ("std::span(all)));", "std::span(all)), " + skew + "u);")]
done = 0
for old, new in edits:
    if t.count(old) == 1:
        t = t.replace(old, new); done += 1
# What the app was told and where it put its data, both as a remainder of 64 (the addresses vary from run to run).
lines = t.split("\n")
k = [i for i, l in enumerate(lines) if l.startswith("    address_ = ")]
if len(k) == 1:
    lines.insert(k[0] + 1, "    LogInfo() << LogCategory() << \"offset.sh: the address told is \" << first % 64u << \" past a multiple of 64, "
                 "the data at \" << address_ % 64u << End();"); done += 1
if done != 4: raise SystemExit(f"the skew found {done} of its places")
f.write_text("\n".join(lines))
'

run() {   # $1 name, $2 app (b), $3 skew, $4 patch or empty
    local d=$WORK/$1
    mkdir -p "$d"
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$d" > /dev/null
    cp "$COURSE/Apps/107$2/expected.spec" "$d/"
    echo "==== $1"
    if [[ -n "$4" ]]; then
        sed -n '1p' "$4"
        (cd "$d" && patch -s -p1 < "$4") || { echo "the patch does not apply"; return; }
    fi
    python3 -c "$SKEW_PY" "$d/Source/Fireflies.cpp" "$3" || return
    echo "forced: the address told $3 bytes past the buffer's"
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" 2>&1 \
        | sed "s|$d/||g" \
        | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' \
        | grep -v '^$' | grep -v 'DebugPrintf logs to the Information\|validation is adjusting settings' | cut -c1-230
    echo "exit: ${PIPESTATUS[0]}"
    grep -h "offset.sh:" "$d/Build/run.log" | sed -E 's/^[0-9:.]+ +INFO +[A-Za-z]+ +//; s/ +[A-Za-z]+\.cpp:[0-9]+$//'
    rm -rf "$d/Build" "$d/Output"
}

run reference-b-skew-4 b 4 ""
run reference-b-skew-8 b 8 ""
run b28-not-rounded-skew-4 b 4 "$HERE/variants/b28-not-rounded.patch"
run b29-written-at-0-skew-4 b 4 "$HERE/variants/b29-written-at-0.patch"
echo "offset exit 0"
