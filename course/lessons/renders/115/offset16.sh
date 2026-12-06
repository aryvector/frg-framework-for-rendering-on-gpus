#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine
# Lessons 115 to 117: the instance records at a non-zero offset into their buffer. Here every buffer's address is a
# multiple of 16, so the finished apps always put their records at offset 0. This run forces another offset: each of the
# six finished reference apps (115a, 115b, 116a, 116b, 117a, 117b) is copied as after its last step, its records'
# buffer made 31 bytes larger than the records instead of 15, and the records' address taken 16 bytes past the first
# multiple of 16; then built and run as RunApps does (frgtools/refapp.sh: the five stages and the app's spec).
# The negative control: in the copies of 116a and 117b, the records written every frame at offset 0 instead of their
# offset, while the build still reads them 16 bytes in: the run must fail, or this run could not have seen a wrong offset.
#   bash offset16.sh > offset16.out 2>&1
set -u
B=${MAINTAINERS}/lessons
C=/home/you/gpud-course
W=SCRATCH; rm -rf "$W"; mkdir -p "$W"

# edit FILE OLD NEW: replace OLD, which must be in FILE exactly as many times as the fourth argument says (default 1).
edit() {
    python3 - "$@" <<'PY'
import sys
path, old, new = sys.argv[1], sys.argv[2], sys.argv[3]
want = int(sys.argv[4]) if len(sys.argv) > 4 else 1
text = open(path).read()
if text.count(old) != want:
    sys.exit(f"{path}: {old!r} is there {text.count(old)} times, not {want}")
open(path, 'w').write(text.replace(old, new))
PY
}

offset16() {   # $1 app folder, $2 file under Source/, $3 how many buffers of records it makes
    local f="$1/Source/$2"
    edit "$f" 'RayTracing::AlignUp(*start, 16u);' 'RayTracing::AlignUp(*start, 16u) + 16u;' || return 1
    edit "$f" '.SetSize(all.size_bytes() + 15u)' '.SetSize(all.size_bytes() + 31u)' || return 1
    if [[ "$3" == 2 ]]; then
        edit "$f" '.SetSize(drones_ * sizeof(VkAccelerationStructureInstanceKHR) + 15u)' \
                  '.SetSize(drones_ * sizeof(VkAccelerationStructureInstanceKHR) + 31u)' || return 1
    fi
}

run() {   # $1 name, $2 app folder, $3 spec
    echo "==== $1"
    cp "$3" "$2/expected.spec"
    flock SCRATCH bash /home/you/frgtools/refapp.sh "$2" 2>&1 | grep -E '^\[|passing|exit code' | grep -v '^\[0/5\]'
    echo "exit: ${PIPESTATUS[0]}"
    rm -rf "$2/Build" "$2/Output"
}

copy() {   # $1 app (115a ...), $2 folder
    python3 /home/you/frgtools/unmark.py "$B/${1:0:3}/answer/${1:3:1}" "$2" > /dev/null
}

for app in 115a:Chain.cpp:1 115b:Planet.cpp:1 116a:Meadow.cpp:1 116b:Asteroids.cpp:1 117a:Sunflower.cpp:1 117b:Skyline.cpp:2; do
    IFS=: read -r name file buffers <<< "$app"
    d=$W/$name; copy "$name" "$d"
    offset16 "$d" "$file" "$buffers" || { echo "$name: the edit does not apply"; continue; }
    run "$name, records 16 bytes into a buffer 31 bytes larger" "$d" "$C/Apps/$name/expected.spec"
done

echo "==== negative control: the records written every frame at offset 0, read 16 bytes in"
for app in 116a:Meadow.cpp:1 117b:Skyline.cpp:2; do
    IFS=: read -r name file buffers <<< "$app"
    d=$W/$name-wrong; copy "$name" "$d"
    offset16 "$d" "$file" "$buffers" || { echo "$name: the edit does not apply"; continue; }
    if [[ $name == 116a ]]; then
        edit "$d/Source/$file" 'instances_->Write(std::as_bytes(std::span(records_)), recordsAt_)' \
                               'instances_->Write(std::as_bytes(std::span(records_)), 0u)' || continue
    else
        edit "$d/Source/$file" 'slot.records->Write(std::as_bytes(std::span(records)), slot.recordsAt)' \
                               'slot.records->Write(std::as_bytes(std::span(records)), 0u)' || continue
    fi
    run "$name, as above, and the per-frame records at offset 0" "$d" "$C/Apps/$name/expected.spec"
done
rm -rf "$W"
