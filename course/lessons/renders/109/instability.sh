#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 109: why the synchronization test checks the layer's status message rather than make a hazard.
# Builds the framework's tests of Lessons 109, 10 and 15 against the reference framework twice: as shipped, and with
# the synchronization test making two fills with no barrier (the hazard) in the test process and looking for it
# ("WRITE_AFTER_WRITE", in the text of layers 1.3.275 and 1.4.357 alike); runs each N times (default 12) and counts
# the runs that passed, failed a check, crashed or hung (10 minutes). The first line names the layer that ran.
#   bash instability.sh COURSE [N] > instability357.out 2> instability357.err   (the course's layer, 1.4.357)
#   bash with275.sh bash instability.sh COURSE [N] > instability.out 2> instability-crashes.txt   (layer 1.3.275)
# (the names the page and Test109LayerTools.cpp cite: instability.out for 1.3.275)
# (stderr: the shell's report of each crash, and the test runner's CRASHED line for it, with the test's name)
set -u
C=$(cd "${1:-/home/you/gpud-course}" && pwd); N=${2:-12}; H=${MAINTAINERS}; B=$(mktemp -d)
echo "the validation layer: $(vulkaninfo --summary 2>/dev/null | grep -o 'VK_LAYER_KHRONOS_validation .*' | head -1 | awk '{print $(NF-2)}')"
mkdir -p "$B/W"; cp -r "$C/frg/include" "$B/W/include"; cp -r "$H/engine_reference/include/." "$B/W/include/"; cp "$H/engine_reference/refimpl.cpp" "$B/W/"
python3 - "$C/frg/tests/Test109LayerTools.cpp" "$B/T109hazard.cpp" <<'PY' || exit 1
import sys
s = open(sys.argv[1]).read()
a = '''        ToolGpu gpu(PlanLayerTools(sync), heard);
    }
    CHECK_MESSAGE(heard.Any(ListsSync), heard.Sample("nable"));'''
b = '''        ToolGpu gpu(PlanLayerTools(sync), heard);
        Words words(*gpu.device);
        Submit(*gpu.device, [&](VkCommandBuffer cmd) {
            vkCmdFillBuffer(cmd, words.buffer, 0u, 64u, 1u);
            vkCmdFillBuffer(cmd, words.buffer, 0u, 64u, 2u);   // the hazard, in the test process
        });
    }
    CHECK_MESSAGE(heard.Any([](const std::string& m) { return m.find("WRITE_AFTER_WRITE") != std::string::npos; }),
                  heard.Sample("WRITE_AFTER_WRITE"));'''
assert s.count(a) == 1, 'the synchronization test no longer reads as this script expects'
open(sys.argv[2], 'w').write(s.replace(a, b))
PY
cd "$C/frg"
F=(-std=c++20 -O1 -I "$B/W/include" -I third_party -I tests -DFRG_HAS_SHADERC=1)
# compiled once: the reference framework and the tests both variants share
for s in "$B/W/refimpl.cpp" tests/TestMain.cpp tests/Test10Creation.cpp tests/Test10Result.cpp tests/Test15Buffer.cpp; do
    g++ "${F[@]}" -c "$s" -o "$B/$(basename "${s%.cpp}").o" 2> "$B/build.log" || { head -5 "$B/build.log"; exit 1; }
done
for v in shipped hazard; do
    T=tests/Test109LayerTools.cpp; [[ $v == hazard ]] && T=$B/T109hazard.cpp
    g++ "${F[@]}" -c "$T" -o "$B/$v-109.o" 2> "$B/$v.log" || { head -5 "$B/$v.log"; exit 1; }
    g++ "$B/$v-109.o" "$B"/refimpl.o "$B"/TestMain.o "$B"/Test10Creation.o "$B"/Test10Result.o "$B"/Test15Buffer.o \
        -lshaderc -o "$B/$v" -pthread -lvulkan 2> "$B/$v.log" || { head -5 "$B/$v.log"; exit 1; }
    crashed=0; hung=0; passed=0; failed=0
    for i in $(seq 1 "$N"); do
        FRG_NO_RECORD=1 timeout 600 "$B/$v" -r=plain > "$B/run.txt" 2>&1; r=$?
        if [[ $r -eq 124 ]]; then hung=$((hung+1)); elif grep -q CRASHED "$B/run.txt"; then crashed=$((crashed+1)); elif [[ $r -eq 0 ]]; then passed=$((passed+1)); else failed=$((failed+1)); fi
        # each run that crashed: the test it crashed in and the signal, as the test runner reported them, on stderr
        grep -A1 '^  CRASHED' "$B/run.txt" | sed "s/^/$v run $i: /" >&2
    done
    echo "$v: $N runs of Lessons 109, 10 and 15 in one process: $passed passed, $failed failed a check, $crashed crashed, $hung hung"
done
rm -rf "$B"
