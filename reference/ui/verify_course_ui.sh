#!/usr/bin/env bash
# The course interface, end to end, with the real tools, in a scratch progress folder.
#   verify_course_ui.sh <course folder> <shadertool binary> <engine reference folder>
# Needs node with jsdom (npm install jsdom) on NODE_PATH.
set -u
C=$1; ST=$2; REF=$3; HERE="$(cd "$(dirname "$0")" && pwd)"
export COURSE="$C" FRG_PROGRESS_DIR=$(mktemp -d)
COURSE="$C" node "$HERE/status_test.js" || exit 1
cd "$C"
tools/course/frgcourse.sh help >/dev/null || { echo "  the course helper does not build"; exit 1; }
# shader-02: pass, then a regression
T=$(mktemp -d); printf '#version 450\nlayout(location=0) out vec4 c;\nvoid main(){ c = vec4(1.0, 128.0/255.0, 0.0, 1.0); }\n' > "$T/lesson02.frag"
"$ST" "$T/lesson02.frag" --check shader-specs/lesson02.spec >/dev/null 2>&1
sleep 1; sed -i 's/vec4(1.0, 128.0\/255.0, 0.0, 1.0)/vec4(0.1, 0.1, 0.9, 1.0)/' "$T/lesson02.frag"
"$ST" "$T/lesson02.frag" --check shader-specs/lesson02.spec >/dev/null 2>&1
# engine-123: pass with the reference, then a regression with one line broken
cd frg
g++ -std=c++20 -I "$REF" -I third_party -I tests tests/TestMain.cpp tests/TestCraft.cpp tests/TestBonus.cpp tests/Test123*.cpp "$REF/refimpl.cpp" -o "$T/t94" -pthread -lvulkan && "$T/t94" -r=plain -ts=L94 >/dev/null
mkdir -p "$T/brk/frg"; cp "$REF"/frg/*.hpp "$T/brk/frg/"; cp "$REF/refimpl.cpp" "$T/brk/"
sed -i 's|return instanceOffset + geometryIndex \* raySbtStride + raySbtOffset;|return instanceOffset + raySbtOffset;|' "$T/brk/frg/ShaderBindingTable.hpp"
sleep 1; g++ -std=c++20 -I "$T/brk" -I third_party -I tests tests/TestMain.cpp tests/TestCraft.cpp tests/TestBonus.cpp tests/Test123*.cpp "$T/brk/refimpl.cpp" -o "$T/t94b" -pthread -lvulkan && "$T/t94b" -r=plain -ts=L94 >/dev/null
cd "$C"
ls "$FRG_PROGRESS_DIR/results" | tr '\n' ' ' | sed 's/^/  recorded by the real tools: /'; echo
PORT=8391; tools/course/build/frgcourse serve $PORT --no-open > "$T/serve.log" 2>&1 & PID=$!
sleep 1
BASE="http://localhost:$PORT/" node "$HERE/ui_e2e.js"; rc=$?
BASE="http://localhost:$PORT/" node "$HERE/tree_e2e.js" | grep -E "passing|FAIL" || rc=1
BASE="http://localhost:$PORT/" node "$HERE/hub_e2e.js" | grep -E "passing|FAIL" || rc=1
BASE="http://localhost:$PORT/" node "$HERE/reveal_e2e.js" | grep -E "passing|FAIL" || rc=1
kill $PID 2>/dev/null; wait $PID 2>/dev/null
rm -rf "$T" "$FRG_PROGRESS_DIR"
exit $rc
