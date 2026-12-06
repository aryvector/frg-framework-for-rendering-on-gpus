#!/usr/bin/env bash
# App B's calls to BindlessIndexAllocator over three frames (slots.cpp), run against the course's reference
# framework, as refapp.sh builds it.   bash slots.sh > slots.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
source /opt/vulkan14/env.sh
C=/home/you/gpud-course; CACHE=/tmp/work-0/refapp-cache; W=$(mktemp -d)
# The reference framework's object: refapp.sh makes it when it is not there.
if [[ ! -f $CACHE/refimpl.o ]]; then
    python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$W/b" > /dev/null
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$W/b" --build-only > /dev/null 2>&1
fi
GLFW=""; pkg-config --exists glfw3 2>/dev/null && GLFW="$(pkg-config --libs glfw3)"
flock /tmp/work-0/app.lock g++ -std=c++20 -O1 -I "$CACHE/include" -I "$C/frg/third_party" "$HERE/slots.cpp" "$CACHE/refimpl.o" \
    -lvulkan -lshaderc $GLFW -pthread -o "$W/slots" 2> "$W/build.log" || { cat "$W/build.log"; exit 1; }
"$W/slots"
rm -rf "$W"
