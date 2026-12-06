#!/usr/bin/env bash
# Fixit 67a's two variants with validation layer 1.4.357 (22 November): the fixit's main.cpp and each variant's
# Deferred.hpp, built against the reference framework as refapp.sh caches it (frgtools/refapp.sh: refimpl.cpp compiled
# with the course's headers), then run. This is what FixIt's [2/3] running step builds; FixIt's judging is not run.
#   bash variants/run357.sh >> variants.txt 2>&1      (after any refapp.sh run has filled the cache)
set -u
source /opt/vulkan14/env.sh
C=/home/you/gpud-course; H=$(cd "$(dirname "$0")" && pwd); CACHE=/tmp/work-0/refapp-cache
F=$(ls -d "$C"/fixit/67a-*/ | head -1); W=$(mktemp -d)
vulkaninfo --summary 2>/dev/null | grep VK_LAYER_KHRONOS_validation | sed 's/  */ /g'
for v in stage hand; do
    echo "== variant '$v', layer 1.4.357"
    mkdir -p "$W/$v"; cp "$F/main.cpp" "$H/$v/Deferred.hpp" "$W/$v/"
    g++ -std=c++20 -O1 -DFRG_HAS_SHADERC=1 -DFRG_HAS_GLFW=1 -I "$CACHE/include" -I "$C/frg/third_party" "$W/$v/main.cpp" \
        "$CACHE/refimpl.o" -lvulkan -lshaderc $(pkg-config --libs glfw3) -pthread -o "$W/$v/app" || continue
    (cd "$W/$v" && ./app > run.log 2>&1; r=$?; sed 's/^[0-9:.]* *//' run.log; echo "exit $r")
done
rm -rf "$W"
