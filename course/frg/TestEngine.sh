#!/usr/bin/env bash
# TestEngine.sh - build the tests and run one lesson's suite.
#   TestEngine.sh            every lesson
#   TestEngine.sh 1          lesson 1 only
#   TestEngine.sh 1 upto     lesson 1 and everything before it
#   TestEngine.sh 1 verbose  full doctest output, file and line detail
#   TestEngine.sh 1 sanitize built with AddressSanitizer and UndefinedBehaviorSanitizer: an out-of-bounds write names the
#                            line that did it
#   TestEngine.sh list       which lessons have tests
#   TestEngine.sh bonus      the optional harder problems
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1
. ./EngineEnv.sh

what=${1:-} mode=${2:-}
[[ $what =~ ^0*([0-9]+)$ ]] && what=${BASH_REMATCH[1]}

# Lessons and test sources are discovered from the files present, never listed by hand.
lessons=()
while read -r n; do lessons+=("$n"); done < <(ls tests | sed -nE 's/^Test([0-9]{2,3})[^0-9].*\.cpp$/\1/p' | sort -un)

if [[ $what == list ]]; then
    echo "Engine lessons:       ${lessons[*]}"
    echo "Tests written so far: ${lessons[*]}"
    exit 0
fi
usage() {
    printf '\n  "%s" is not a lesson number.\n\n' "$what"
    cat <<'TEXT'
  Usage:  frg/TestEngine.sh 11          one lesson
          frg/TestEngine.sh 11 upto     that lesson and everything before it
          frg/TestEngine.sh list        which lessons have tests
          frg/TestEngine.sh bonus       the optional harder problems

TEXT
    exit 2
}
asked=0 pad=
if [[ $what =~ ^[0-9]+$ ]]; then
    asked=$what; printf -v pad '%02d' "$asked"
elif [[ $mode == upto || ( -n $what && $what != verbose && $what != bonus ) ]]; then
    usage
fi

# A lesson with no tests yet should say so, not report someone else's failures.
if (( asked )) && [[ $mode != upto && " ${lessons[*]} " != *" $pad "* ]]; then
    echo
    if compgen -G "../testing/$pad-*" >/dev/null; then
        echo "  Lesson $pad is a testing lesson: you write its tests, and the judge checks them."
        echo "  Check it from the course folder with:  ./JudgeTests.sh $pad"
    elif ! compgen -G "../lessons/$pad-*.html" >/dev/null; then
        echo "  Lesson $pad is not written yet."
    elif [[ -f ../Apps/${pad}a/README.md ]]; then
        echo "  Lesson $pad is an app lesson, with no engine tests."
        echo "  Check it from the course folder with:  ./RunApps.sh $pad"
    else
        echo "  Lesson $pad is a shader lesson, with no engine tests."
        echo "  Check it from the course folder with:  ./shadertool.sh --file yours.frag --check shader-specs/lesson$pad.spec"
    fi
    printf '  Tests exist for: %s\n\n' "${lessons[*]}"
    exit 2
fi

# The tests of the lessons up to the one asked for, and no further: lesson 01 needs lesson 01's functions, not the whole
# engine's. With no lesson named, every lesson; the harder problems only in bonus mode.
src=(tests/TestMain.cpp tests/TestCraft.cpp)
[[ $what == bonus ]] && src+=(tests/TestBonus.cpp)
upto=()
for n in "${lessons[@]}"; do
    (( asked && 10#$n > asked )) && continue
    upto+=("L$n") src+=(tests/Test"$n"[!0-9]*.cpp)
done

frg_find_compiler || exit 1
frg_find_vulkan || exit 1
frg_engine_sources src
src+=("${FRG_ENGINE_SRC[@]}")
mkdir -p build
log=build/build.log

# The two builds keep their objects apart, so going from one to the other compiles nothing twice.
objects=build/objects sanitize=()
echo "building with $FRG_CXX..."
if [[ $mode == sanitize ]]; then
    # GCC 15 and later stop at a bad index inside std::vector by themselves, naming the library's line and not yours:
    # off here, so the sanitizer reports the access.
    objects=build/objects-sanitize sanitize=(-fsanitize=address,undefined -D_GLIBCXX_NO_ASSERTIONS)
    # Memory never freed is not reported: a Vulkan driver keeps some until the program ends.
    export ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1
    echo "  building with AddressSanitizer (slower, and far more specific)"
fi

build_failed() {
    printf '\nBUILD FAILED\n'
    grep -E 'error|undefined reference' "$log"
    printf '\n  Full output in frg/%s\n' "$log"
    exit 1
}
frg_compile "$objects" "$log" "${FRG_FLAGS[@]}" "${sanitize[@]}" -Iinclude -isystem third_party -Itests "${FRG_VK[@]}" -- "${src[@]}" || build_failed

# --no-demangle: MissingReport binds each missing function by its linker name.
stubbed=
link=("$FRG_CXX" "${sanitize[@]}" "${FRG_OBJS[@]}" -o build/FrgTests -Wl,--no-demangle "${FRG_LINK[@]}")
rm -f build/FrgTests
if ! "${link[@]}" >> "$log" 2>&1; then
    grep -q 'undefined reference' "$log" || build_failed
    # tools/MissingReport.cpp turns the linker's list into the earliest unfinished lesson's functions, grouped by the file
    # each one is written in. It uses the standard library only, so it builds before the engine.
    if [[ ! -x build/MissingReport || tools/MissingReport.cpp -nt build/MissingReport ]]; then
        if ! "$FRG_CXX" -std=c++20 -O1 tools/MissingReport.cpp -o build/MissingReport > build/missing.log 2>&1; then
            printf '\nNot implemented yet - and the helper that sorts the list did not build:\n'
            cat build/missing.log
            exit 1
        fi
    fi
    # With a lesson asked for, the tests run anyway: each missing function is linked to a stand-in, and each test runs on
    # its own, so the ones that need nothing missing pass and the others say which function they wait for.
    stubs=()
    [[ $asked != 0 || $what == bonus ]] && stubs=(--stubs build)
    rm -f build/MissingStubs.cpp build/MissingStubs.rsp
    build/MissingReport "$log" include "$asked" frg/TestEngine.sh "${stubs[@]}" > build/missing.txt
    [[ -s build/missing.txt ]] || build_failed       # a link error MissingReport cannot place
    if [[ ! -f build/MissingStubs.cpp ]] ||
       ! "$FRG_CXX" "${sanitize[@]}" -c build/MissingStubs.cpp -o build/MissingStubs.o > build/stubs.log 2>&1 ||
       ! "${link[@]}" build/MissingStubs.o @build/MissingStubs.rsp >> build/stubs.log 2>&1; then
        cat build/missing.txt
        exit 1
    fi
    stubbed=yes
fi
frg_show_warnings "$log"

run=(-r=plain)
[[ $what == verbose || $mode == verbose ]] && run=()
if [[ $what == bonus ]]; then run+=(-ts=bonus)
elif [[ $mode == upto ]]; then run+=("-ts=$(IFS=,; echo "${upto[*]}")")
elif (( asked )); then run+=("-ts=L$pad")
fi

# Some functions are still missing: every test runs on its own, then the list of what to write.
if [[ -n $stubbed ]]; then
    build/FrgTests "${run[@]}" --frg-isolate; rc=$?
    cat build/missing.txt
    exit $rc
fi
# The test framework exits 0 when everything passes and 1 when a test fails. Any other code is a crash: usually an
# out-of-bounds write, and the crash came later, somewhere unrelated.
build/FrgTests "${run[@]}"; rc=$?
if (( rc > 1 )); then
    printf '\n  The tests did not fail: they crashed (exit code %s).\n' "$rc"
    echo "  That usually means your code wrote or read out of bounds, and the"
    echo "  crash came later, somewhere unrelated to the mistake."
    if [[ $mode != sanitize ]]; then
        printf '  Run the same lesson under AddressSanitizer to find the line:\n\n      frg/TestEngine.sh %s sanitize\n' "$1"
    fi
    echo
fi
exit $rc
