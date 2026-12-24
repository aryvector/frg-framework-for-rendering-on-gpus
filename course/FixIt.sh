#!/usr/bin/env bash
# FixIt.sh - build and judge one fixit: broken code to fix, a test to write, something to build, or a measurement to judge.
#
#   ./FixIt.sh 11a        one fixit, whose folder is fixit/11a-*
#   ./FixIt.sh list       every fixit, with its kind and title
#   ./FixIt.sh 02a --verbose   a shader fixit, naming the checks that pass as well
#   ./FixIt.sh 11a --fresh     take the course's version again; yours moves to fixit/.old/
#
# You work in your own copy, fixit/11a-*; the course keeps its version in originals/fixit/11a-*, which a git pull updates.
# The first run makes your copy, and a later one tells you if the course has changed the fixit since
# (tools/course/MyCopies.sh does both).
#
# Each fixit folder has a fixit.txt saying what it is: title, kind - debug, test, build, judge or tests (their tests,
# judged by JudgeTests) - engine: none or the lessons it builds on, and vulkan: yes or no, whether the fixit's own C++
# links Vulkan (a shader fixit builds no C++ and says no: it runs through shadertool, which always uses your GPU). Three
# stages, reported separately: build, run, judge.
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1
. frg/EngineEnv.sh

# field <folder> <name> - the value of "name:" in the folder's fixit.txt
field() { sed -nE "s/^$2:[[:space:]]*//p" "$1/fixit.txt" | tail -1 | tr -d '\r'; }

if [[ ${1:-} == list ]]; then
    for d in originals/fixit/*/; do
        [[ -f $d/fixit.txt ]] || continue
        n=${d#originals/fixit/}
        printf '  %-4s   %s    %s\n' "${n%%-*}" "$(field "$d" kind)" "$(field "$d" title)"
    done
    exit 0
fi
if [[ ! ${1:-} =~ ^0*([0-9]+)([a-z])$ ]]; then
    printf '\n  Usage:  ./FixIt.sh 11a     build and judge one fixit\n          ./FixIt.sh list    every fixit\n\n'
    exit 2
fi
printf -v id '%02d%s' "${BASH_REMATCH[1]}" "${BASH_REMATCH[2]}"
shopt -s nullglob; found=(originals/fixit/"$id"-*/); shopt -u nullglob
if (( ${#found[@]} != 1 )); then
    printf '\n  There is no fixit %s. ./FixIt.sh list shows them all.\n\n' "$id"
    exit 2
fi
name=$(basename "${found[0]}")
fresh= verbose=
for a in "${@:2}"; do
    [[ $a == --fresh ]] && fresh=--fresh
    [[ $a == --verbose ]] && verbose=--verbose
done
# Your copy, fixit/NAME: made now if it is not there yet, brought up to date if the course changed it and you did not.
tools/course/MyCopies.sh fixit "$name" $fresh || exit 1
dir=fixit/$name
kind=$(field "$dir" kind) engine=$(field "$dir" engine) vulkan=$(field "$dir" vulkan)
printf 'Fixit %s - %s\n\n' "$id" "$(field "$dir" title)"

# A fixit built on your engine is only fair if your engine is right: otherwise the bug you hunt might be in your own
# lesson, not in the fixit. TestEngine records each lesson's last result; each one named must have passed.
FRG_ENGINE_SRC=()
if [[ -n $engine && $engine != none ]]; then
    for lesson in $engine; do
        printf -v p '%02d' "$((10#$lesson))"
        if ! grep -q '"status":"pass"' "${FRG_PROGRESS_DIR:-progress}/results/engine-$p.json" 2>/dev/null; then
            echo "  This fixit builds on your Lesson $p, which has not passed yet."
            echo "  Run  frg/TestEngine.sh $lesson  until it passes, then come back: otherwise the bug you"
            printf '  find might be in your engine, not in the fixit.\n\n'
            exit 2
        fi
    done
    frg_engine_sources frg/src
fi
# A fixit of their tests is judged as a testing lesson is: the correct code and the planted bugs, in every world.
[[ $kind == tests ]] && exec ./JudgeTests.sh "$dir"
# Your engine calls Vulkan from Lesson 05 on, so a fixit built on it links Vulkan whatever its own code needs.
(( ${#FRG_ENGINE_SRC[@]} )) && vulkan=yes
build=$dir/build
mkdir -p "$build"

# A shader fixit (fixit.txt names "shader:", and optionally "vert:") is checked by shadertool against the fixit's own
# fixit.spec, exactly as a shader lesson is: nothing to build, and PASS when every check passes.
shader=$(field "$dir" shader) vert=$(field "$dir" vert)
if [[ -n $shader ]]; then
    printf '[1/2] checking %s with shadertool\n\n' "$shader"
    root=$PWD
    # A fixit is practice: its run must not stand as the lesson's own shadertool result in progress/.
    ( cd "$build" && FRG_NO_RECORD=1 "$root/shadertool.sh" --file "$root/$dir/$shader" ${vert:+--vert "$root/$dir/$vert"} $verbose --check "$root/$dir/fixit.spec" > check.log 2>&1 )
    rc=$?
    grep -vF '[shadertool] wrote' "$build/check.log"
    if [[ -f $build/.frg_check.png ]]; then
        mv -f "$build/.frg_check.png" "$build/picture.png"
        printf '\n  The picture the checks read: %s/picture.png\n' "$build"
    fi
    printf '\n[2/2] judging\n'
    if (( ! rc )); then printf '  PASS\n\n'; exit 0; fi
    printf '  Not yet. Read the checks above against the shader, then try again.\n\n'
    exit 1
fi

frg_find_compiler || exit 1
FRG_VK=() FRG_LINK=()
if [[ $vulkan == yes ]]; then frg_find_vulkan || exit 1; fi
flags=("${FRG_FLAGS[@]}" -Ifrg/include -isystem frg/third_party "${FRG_VK[@]}")

# build <program> <folder holding UnderTest.hpp, or ""> <sources...>: the fixit's sources, and your engine's if it builds
# on it. The engine's objects are RunApps.sh's, so your engine is not compiled again for each fixit.
build() {
    local exe=$1 under=$2 engine=(); shift 2
    if (( ! ${#FRG_ENGINE_SRC[@]} )) || frg_compile Apps/.frg/objects "$exe.log" "${flags[@]}" -- "${FRG_ENGINE_SRC[@]}"; then
        (( ${#FRG_ENGINE_SRC[@]} )) && engine=("${FRG_OBJS[@]}")
        frg_compile "$exe.obj" "$exe.log" "${flags[@]}" ${under:+"-I$under"} "-I$dir" -- "$@" &&
            "$FRG_CXX" "${FRG_OBJS[@]}" "${engine[@]}" -o "$exe" "${FRG_LINK[@]}" >> "$exe.log" 2>&1 && return 0
    fi
    printf '\n  It did not build:\n'
    grep -E 'error|undefined reference' "$exe.log"
    printf '\n  Full output in %s\n\n' "$exe.log"
    exit 1
}
# run <program>: runs it, keeps its output beside it, prints it, and sets rc to its exit code
run() {
    "$1" > "$1.run.log" 2>&1
    rc=$?
    cat "$1.run.log"
}
# crashed <exit code>: ends here, saying so, if it was a crash
crashed() {
    (( $1 > 128 )) || return 0
    printf '\n  The program did not fail: it crashed (exit code %s, signal SIG%s).\n\n' "$1" "$(kill -l $(( $1 - 128 )))"
    exit 1
}
shopt -s nullglob
case $kind in
debug|build|judge)
    echo "[1/3] building"
    build "$build/fixit" "" "$dir"/*.cpp
    printf '[2/3] running\n\n'
    run "$build/fixit"
    printf '\n[3/3] judging\n'
    crashed $rc
    if [[ $kind == judge ]]; then
        echo "  Those are the measurements. Decide, and write why in NOTEBOOK/fixit-$id.md."
        printf '  Then open "My take" on the page and compare.\n\n'
        exit 0
    fi
    if (( ! rc )) && grep -qx 'PASS' "$build/fixit.run.log"; then printf '  PASS\n\n'; exit 0; fi
    printf '  Not yet. Read the output above against the code, then try again.\n\n'
    exit 1 ;;
test)
    # Your test, MyTest.cpp, with the code's own tests, against their version in theirs/ and against yours in yours/.
    echo "[1/3] building, twice: against their code and against yours"
    build "$build/theirs" "$dir/theirs" "$dir"/*.cpp "$dir"/theirs/*.cpp
    build "$build/yours" "$dir/yours" "$dir"/*.cpp "$dir"/yours/*.cpp
    printf '[2/3] running\n\non their code:\n'
    run "$build/theirs"; a=$rc
    echo "on yours:"
    run "$build/yours"; b=$rc
    printf '\n[3/3] judging\n'
    crashed $a
    crashed $b
    if (( a && ! b )); then printf '  PASS: your test catches their bug.\n\n'; exit 0; fi
    (( a )) || echo "  Not yet: every test passes on their code, so your test does not catch the bug."
    (( b )) && echo "  Not yet: a test fails on yours, so it checks something your code is right not to do."
    echo
    exit 1 ;;
*)
    printf '  %s/fixit.txt does not say a kind this script knows: debug, test, build or judge.\n\n' "$dir"
    exit 2 ;;
esac
