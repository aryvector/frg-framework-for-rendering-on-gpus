#!/usr/bin/env bash
# RunApps.sh - build and check an app lesson's apps (Apps/NNa and Apps/NNb).
#
# Five stages, reported separately, because "it does not work" is several different problems and you want to know which:
#
#   1  the framework builds   your frg/src compiles
#   2  the app builds         Apps/NNx/Source/*.cpp links against it
#   3  the shaders are right  method checks on the compiled SPIR-V (if the assignment has any)
#   4  the app runs           exit code 0, a capture, no validation error
#   5  the picture is right   the checks in Apps/NNx/expected.spec
#
#   ./RunApps.sh 56a          one app
#   ./RunApps.sh 56           both of lesson 56's apps, a then b
#   ./RunApps.sh list         which apps there are
#   ./RunApps.sh 56a window   the same, built with GLFW and run in a window
#   ./RunApps.sh project NAME [window]   one of your own projects, Projects/NAME: what RunProject.sh runs (stages 1, 2
#                             and 4; a project has no checks, and nothing is recorded)
#
# The run writes into Apps/NNx/Output/RunApps (its own folder, so a run of yours with your own options, in
# Apps/NNx/Output, is left alone). A hung app is not stopped: if stage 4 sits there, press Ctrl-C. A hang there is usually
# a fence or semaphore that is never signalled.
#
# Without the word window the apps are built without GLFW and run offscreen, as every check runs them. With it, stage 4
# opens a window for the frames the run draws, then closes it. GLFW is the system's if it is installed (3.3 or newer),
# else the bundled one, built once from shadertool/third_party/glfw into Apps/.frg/glfw.
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1
. frg/EngineEnv.sh

apps=$(ls Apps | grep -E '^[0-9]+[ab]$' | sort -V | tr '\n' ' ')
[[ -n $apps ]] || apps="none yet"

if [[ ${1:-} == list ]]; then
    echo "Apps: $apps"
    exit 0
fi
usage() {
    cat <<'TEXT'

  Usage:  ./RunApps.sh 56a     build and check one app
          ./RunApps.sh 56      both of lesson 56's apps
          ./RunApps.sh list    which apps there are
          ./RunApps.sh 56a window   the same, built with GLFW and run in a window

TEXT
    exit 2
}
usage_project() {
    cat <<'TEXT'

  Usage:  ./RunProject.sh NAME          build your project Projects/NAME and run it
          ./RunProject.sh NAME window   the same, built with GLFW and run in a window until you close it
  NAME: a letter, then letters, digits, _ and -, 40 at most.

TEXT
    exit 2
}

project= window=
if [[ ${1:-} == project ]]; then
    project=yes id=${2:-} word=${3:-} st1='[1/3]' st2='[2/3]' st4='[3/3]'
    [[ $id =~ ^[A-Za-z][A-Za-z0-9_-]{0,39}$ && ( -z $word || $word == window ) ]] || usage_project
    dir=Projects/$id
    if [[ ! -d $dir/Source ]]; then
        printf '\n  No project %s: there is no Projects/%s/Source. FRG Hub'"'"'s Projects page makes one.\n\n' "$id" "$id"
        exit 2
    fi
else
    word=${2:-} st1='[1/5]' st2='[2/5]' st4='[4/5]'
    [[ ${1:-} =~ ^0*([0-9]+)([ab]?)$ && ( -z $word || $word == window ) ]] || usage
    printf -v num '%02d' "${BASH_REMATCH[1]}"
    letter=${BASH_REMATCH[2]}
    if [[ -z $letter ]]; then
        # Both apps of a lesson: each in turn, and the result is the worse of the two.
        worst=0 found=
        for x in a b; do
            [[ -d Apps/$num$x ]] || continue
            found=yes
            echo "================================ App $num$x ================================"
            ./RunApps.sh "$num$x" ${word:+"$word"}; rc=$?
            (( rc > worst )) && worst=$rc
        done
        if [[ -z $found ]]; then
            printf '\n  No apps for lesson %s. Apps exist for: %s\n\n' "$num" "$apps"
            exit 2
        fi
        exit $worst
    fi
    id=$num$letter dir=Apps/$num$letter
    if [[ ! -d $dir ]]; then
        printf '\n  No app %s. Apps exist for: %s\n\n' "$id" "$apps"
        exit 2
    fi
fi
[[ $word == window ]] && window=--window

# Prints the message, then records the failure for the course pages; recording never changes the result.
fail() {
    printf '\n  %s\n\n' "$1"
    if [[ -z $project ]]; then
        if [[ -n ${2:-} ]]; then tools/course/frgcourse.sh record app "$id" fail --error "$1" --errors-from "$2" >/dev/null 2>&1
        else tools/course/frgcourse.sh record app "$id" fail --error "$1" >/dev/null 2>&1; fi
    fi
    exit 1
}

frg_find_compiler || exit 1
frg_find_vulkan || exit 1
build=$dir/Build
mkdir -p "$build"

# --- 1. the framework -----------------------------------------------------------
echo "$st1 building the framework${window:+, with GLFW}"
frg_engine_sources frg/src
(( ${#FRG_ENGINE_SRC[@]} )) || fail "frg/src/ is empty. The app needs the framework you are writing; start with frg/TestEngine.sh."
# Its objects are kept apart from any app's: every app links the same ones, with GLFW or without.
objects=Apps/.frg/objects glfw=()
if [[ -n $window ]]; then
    objects=Apps/.frg/objects-window
    if pkg-config --exists 'glfw3 >= 3.3' 2>/dev/null; then
        read -r -a glfw < <(pkg-config --cflags glfw3)
        read -r -a glfw_link < <(pkg-config --libs glfw3)
    else
        if [[ ! -f Apps/.frg/glfw/src/libglfw3.a ]]; then
            echo "      GLFW first, once, from shadertool/third_party/glfw"
            mkdir -p Apps/.frg
            frg_cmake shadertool/third_party/glfw Apps/.frg/glfw > Apps/.frg/glfw.log 2>&1 || {
                grep -iE 'error|not found' Apps/.frg/glfw.log
                fail "GLFW did not build. Install your system's GLFW package instead (see docs/LINUX-SETUP.md). Full output in Apps/.frg/glfw.log"
            }
        fi
        glfw=(-isystem shadertool/third_party/glfw/include) glfw_link=(Apps/.frg/glfw/src/libglfw3.a)
    fi
    glfw+=(-DFRG_HAS_GLFW=1)
    FRG_LINK+=("${glfw_link[@]}")
fi
if ! frg_compile "$objects" "$build/framework.log" "${FRG_FLAGS[@]}" -Ifrg/include -isystem frg/third_party "${FRG_VK[@]}" "${glfw[@]}" -- "${FRG_ENGINE_SRC[@]}"; then
    printf '\n  Your framework did not compile. This is not the app'"'"'s fault.\n'
    grep 'error' "$build/framework.log"
    fail "Full output in $build/framework.log"
fi
engine=("${FRG_OBJS[@]}")
frg_show_warnings "$build/framework.log"

# --- 2. the app -------------------------------------------------------------
echo "$st2 building the app"
shopt -s nullglob; src=("$dir"/Source/*.cpp); shopt -u nullglob
if (( ! ${#src[@]} )); then
    [[ -n $project ]] && fail "$dir/Source has no .cpp yet: main.cpp, the app's .hpp and its .cpp."
    fail "$dir/Source has no .cpp yet. Read $dir/README.md for the assignment: main.cpp, the app's .hpp and its .cpp."
fi
# The app finds its Source/ (its shaders) through FRG_APP_FOLDER.
if ! frg_compile "$build/objects" "$build/app.log" "${FRG_FLAGS[@]}" -Ifrg/include -isystem frg/third_party "${FRG_VK[@]}" "-DFRG_APP_FOLDER=\"$PWD/$dir\"" -- "${src[@]}" ||
   ! "$FRG_CXX" "${FRG_OBJS[@]}" "${engine[@]}" -o "$build/app" "${FRG_LINK[@]}" >> "$build/app.log" 2>&1; then
    echo
    if grep -q 'undefined reference' "$build/app.log"; then
        echo "  The link failed. These are declared but not written yet:"
        grep -oE 'undefined reference to .*' "$build/app.log" | sort -u
        printf '\n  A framework name belongs to a lesson. frg/TestEngine.sh list shows which\n'
        echo "  lessons have tests; frg/TestEngine.sh N names the functions that lesson expects."
    else
        grep 'error' "$build/app.log"
    fi
    fail "Full output in $build/app.log"
fi
frg_show_warnings "$build/app.log"

# --- 3. the shaders ---------------------------------------------------------
args=()
if [[ -z $project ]]; then
    spec=$PWD/$dir/expected.spec
    [[ -f $spec ]] || fail "$spec is missing. Reinstall the course files for this lesson."
    field() { sed -nE "s/^$1 +//p" "$spec" | head -1 | tr -d '\r'; }
    read -r shader _ < <(field shader)
    read -r -a args < <(field args)
    if [[ -z ${shader:-} ]]; then
        echo "[3/5] checking the shaders: this assignment has no shader method checks"
    else
        echo "[3/5] checking the shader $shader"
        [[ -f $dir/Source/$shader ]] || fail "The assignment's shader checks are for Source/$shader, and $dir has no such file yet."
        if ! ./shadertool.sh "$PWD/$dir/Source/$shader" --check "$spec" --methods-only > "$build/shader.log" 2>&1; then
            cat "$build/shader.log"
            fail "The shader does not yet meet the assignment. The picture is checked later." "$PWD/$build/shader.log"
        fi
    fi
fi

# --- 4. the run -------------------------------------------------------------
echo "$st4 running the app${window:+ in a window}"
out=$dir/Output/RunApps
[[ -n $project ]] && out=$dir/Output/RunProject
rm -rf "${dir:?}/Output/${out##*/}"
mkdir -p "$out"
picture=$PWD/$out/capture.png
# A project in a window runs until the window is closed (--frames 0); its first frame is the capture.
[[ -n $project && -n $window ]] && args=(--frames 0)
# The framework turns the validation layer's synchronization checks on itself (--sync_validation, on by default).
run=$build/run.log
"$build/app" --output_folder "$PWD/$out" --output_image "$picture" "${args[@]}" $window > "$run" 2>&1
rc=$?
# A synchronisation hazard: the layer names its report SYNC-HAZARD-... and its text says "... hazard detected"; a log may
# hold either. It is told apart first, because the app also exits with an error code after one.
if grep -qE 'SYNC-HAZARD|hazard detected' "$run"; then
    printf '\n  The app ran with a synchronisation hazard:\n'
    grep -E 'SYNC-HAZARD|hazard detected' "$run"
    printf '\n  The image may well be correct. That is the point: a missing barrier\n'
    echo "  usually does not change the picture on the machine you test on."
    fail "Full output in $run"
fi
if (( rc )); then
    echo
    if (( rc == 2 )); then echo "  The app refused its command line, exit code 2:"
    elif (( rc > 128 )); then echo "  The app did not fail: it crashed (exit code $rc, signal SIG$(kill -l $(( rc - 128 ))))."
    else echo "  The app exited with code $rc."
    fi
    cat "$run"
    fail "Full output in $run; the app's own log, with every line, in $out"
fi
if grep -q 'Validation Error' "$run"; then
    printf '\n  The app ran with validation errors:\n'
    grep 'Validation Error' "$run"
    fail "Full output in $run"
fi
[[ -f $picture ]] || fail "The app ran but no capture was written to $picture."

if [[ -n $project ]]; then
    printf '\n  Your project %s built and ran. Its log and picture: %s\n\n' "$id" "$out"
    exit 0
fi

# --- 5. the picture ---------------------------------------------------------
echo "[5/5] checking what it drew"
./shadertool.sh --check-image "$picture" --spec "$spec" > "$build/image.log" 2>&1
rc=$?
cat "$build/image.log"
(( rc )) && fail "The picture is not what the assignment asked for. Details above." "$PWD/$build/image.log"

printf '\n  All five stages passed for app %s.\n' "$id"
files=()
for f in "${src[@]}"; do files+=(--file "$PWD/$f"); done
tools/course/frgcourse.sh record app "$id" pass "${files[@]}" >/dev/null 2>&1
printf '  Your framework built it, your app ran it, and the picture is right.\n\n'
