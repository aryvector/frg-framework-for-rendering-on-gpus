#!/usr/bin/env bash
# JudgeTests.sh - judge the tests you write in a testing lesson.
#
#   ./JudgeTests.sh 52       the tests in testing/52-*/MyTests.cpp
#   ./JudgeTests.sh 52 --fresh   the same, after taking the course's MyTests.cpp again (yours moves to testing/.old/)
#   ./JudgeTests.sh list     every testing lesson
#   ./JudgeTests.sh DIR      the tests in DIR/MyTests.cpp, judged by DIR/judge.txt (FixIt runs a fixit of kind "tests" so)
#
# Your tests are built once against the correct subject and once against each planted bug, then run on this GPU and on
# each pretend device the lesson's judge.txt names (this GPU with a layer in front of it that hides features, formats and
# size: tools/pretend-layer). They pass when they pass on the correct code, skip exactly where the device lacks what they
# need, and fail on every planted bug somewhere.
# Four stages: [1/4] build your tests  [2/4] build the pretend layer  [3/4] the correct code  [4/4] the bugs
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1
. frg/EngineEnv.sh

# field <folder> <name> - the value of "name:" in the folder's judge.txt
field() { sed -nE "s/^$2:[[:space:]]*//p" "$1/judge.txt" | tail -1 | tr -d '\r'; }

if [[ ${1:-} == list ]]; then
    for d in testing/*/; do
        [[ -f $d/judge.txt ]] || continue
        n=${d#testing/}
        printf '  %-3s  %s\n' "${n%%-*}" "$(field "$d" title)"
    done
    exit 0
fi
if [[ -n ${1:-} && -f $1/judge.txt ]]; then
    dir=${1%/}
elif [[ ${1:-} =~ ^0*([0-9]+)$ ]]; then
    printf -v n '%02d' "${BASH_REMATCH[1]}"
    shopt -s nullglob; found=(testing/"$n"-*/); shopt -u nullglob
    if (( ${#found[@]} != 1 )); then
        printf '\n  Lesson %s is not a testing lesson. ./JudgeTests.sh list shows them.\n\n' "$n"
        exit 2
    fi
    dir=${found[0]%/}
    printf 'Lesson %s - %s\n\n' "$n" "$(field "$dir" title)"
    # Your MyTests.cpp is your copy of originals/testing/NN-*/MyTests.cpp: made now if it is not there yet, brought up to
    # date if the course changed it and you did not (tools/course/MyCopies.sh). --fresh takes the course's version again.
    fresh=
    [[ ${2:-} == --fresh ]] && fresh=--fresh
    tools/course/MyCopies.sh testing "${dir#testing/}" $fresh || exit 1
else
    printf '\n  Usage:  ./JudgeTests.sh 52     judge the tests of one testing lesson\n          ./JudgeTests.sh list   every testing lesson\n\n'
    exit 2
fi

# The subject calls your engine, so your engine must be right first: TestEngine records each lesson's last result.
for lesson in $(field "$dir" engine); do
    printf -v p '%02d' "$((10#$lesson))"
    if ! grep -q '"status":"pass"' "${FRG_PROGRESS_DIR:-progress}/results/engine-$p.json" 2>/dev/null; then
        echo "  These tests run on your engine up to Lesson $p, which has not passed yet."
        echo "  Run  frg/TestEngine.sh $lesson  until it passes, then come back: otherwise a test of"
        printf '  yours might fail because of your engine, not because of the code it tests.\n\n'
        exit 2
    fi
done
frg_find_compiler || exit 1
frg_find_vulkan || exit 1

b=$dir/build
mkdir -p "$b/obj" "$b/layer"
rm -rf "${b:?}/bin"
mkdir "$b/bin"
failed() {
    printf '\n  It did not build:\n'
    grep -E 'error|undefined reference' "$1"
    printf '\n  Full output in %s\n\n' "$1"
    exit 1
}
flags=("${FRG_FLAGS[@]}" -Ifrg/include -isystem frg/third_party "${FRG_VK[@]}")
tests=(-Ifrg/tests "-I$dir/subject")

echo "[1/4] building your tests, against the correct code and each planted bug"
frg_engine_sources frg/src
frg_compile Apps/.frg/objects "$b/obj/engine.log" "${flags[@]}" -- "${FRG_ENGINE_SRC[@]}" || failed "$b/obj/engine.log"
common=("${FRG_OBJS[@]}")
frg_compile "$b/obj/common" "$b/obj/common.log" "${flags[@]}" "${tests[@]}" -- frg/tests/TestMain.cpp "$dir/MyTests.cpp" || failed "$b/obj/common.log"
common+=("${FRG_OBJS[@]}")
frg_compile "$b/obj/good" "$b/obj/good.log" "${flags[@]}" "${tests[@]}" -- "$dir"/subject/*.cpp || failed "$b/obj/good.log"
"$FRG_CXX" "${common[@]}" "${FRG_OBJS[@]}" -o "$b/bin/good" "${FRG_LINK[@]}" > "$b/bin/good.log" 2>&1 || failed "$b/bin/good.log"
planted=("$dir"/planted/*.cpp)
frg_compile "$b/obj/planted" "$b/obj/planted.log" "${flags[@]}" "${tests[@]}" -- "${planted[@]}" || failed "$b/obj/planted.log"
for i in "${!planted[@]}"; do
    bug=$(basename "${planted[$i]}" .cpp)
    "$FRG_CXX" "${common[@]}" "${FRG_OBJS[$i]}" -o "$b/bin/$bug" "${FRG_LINK[@]}" > "$b/bin/$bug.log" 2>&1 || failed "$b/bin/$bug.log"
done

echo "[2/4] building the pretend layer and the judge"
"$FRG_CXX" -std=c++20 -O1 -shared -fPIC -fvisibility=hidden -Ifrg/include "${FRG_VK[@]}" tools/pretend-layer/PretendLayer.cpp -o "$b/layer/libVkLayer_frg_pretend.so" > "$b/layer/build.log" 2>&1 || failed "$b/layer/build.log"
# The manifest names the library beside it, so it is written here, in the build folder, with the library.
cat > "$b/layer/VkLayer_frg_pretend.json" <<'JSON'
{
    "file_format_version": "1.1.2",
    "layer": {
        "name": "VK_LAYER_FRG_pretend",
        "type": "GLOBAL",
        "library_path": "./libVkLayer_frg_pretend.so",
        "api_version": "1.4.357",
        "implementation_version": "1",
        "description": "The FRG course's pretend device: hides formats, features and image sizes named in FRG_PRETEND"
    }
}
JSON
"$FRG_CXX" -std=c++20 -O1 -Ifrg/include -isystem frg/third_party "${FRG_VK[@]}" tools/judge/Judge.cpp -o "$b/bin/Judge" "${FRG_LINK[@]}" > "$b/bin/judge.log" 2>&1 || failed "$b/bin/judge.log"
validation=no
for layers in "${VULKAN_SDK:+$VULKAN_SDK/share/vulkan/explicit_layer.d}" {/usr/local/share,/usr/share,/etc}/vulkan/explicit_layer.d; do
    [[ -n $layers && -f $layers/VkLayer_khronos_validation.json ]] && validation=yes
done
echo

# [3/4] and [4/4]: the judge runs every version in every world.
root=$PWD
[[ $dir == /* ]] || dir=$root/$dir
b=$dir/build
( cd frg && FRG_NO_RECORD=1 "$b/bin/Judge" "$dir/judge.txt" "$b/bin" "$b/layer" $validation > "$b/judge.out" 2>&1 )
rc=$?
grep -vF 'Loader Message' "$b/judge.out"
exit $rc
