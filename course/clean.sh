#!/usr/bin/env bash
# clean.sh - remove build output. Never touches anything you wrote.
#
#   ./clean.sh            remove build artefacts
#   ./clean.sh --dry-run  show what would go, remove nothing
#
# Safe by construction: only known build directories and artefact patterns are removed. frg/src, frg/app, include and tests
# are never touched.
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1
dry= removed=0
[[ ${1:-} == --dry-run ]] && dry=yes

printf '\nCleaning build output\n\n'
drop() {
    local p
    for p; do
        [[ -e $p ]] || continue
        if [[ -n $dry ]]; then echo "  would remove  $p"; else rm -rf "./${p:?}" && echo "  removed  $p"; fi
        ((removed++))
    done
}
shopt -s nullglob
drop frg/build shadertool/build tools/course/build
# Each fixit's build/ (its program, logs and picture) and each testing lesson's; your files are beside it, and stay.
drop fixit/*/build testing/*/build
# Each app's Build/ (its program and build logs) and Output/ (its runs' logs, summaries and captures), and the framework
# objects RunApps keeps for every app. Your Source/ is never touched.
drop Apps/*/Build Apps/*/Output Apps/.frg
# Your projects' Build/ and the runs RunProject.sh made; your Source/, notes and other output stay.
drop Projects/*/Build Projects/*/Output/RunProject
drop {frg,shadertool}/{CMakeFiles,CMakeCache.txt,cmake_install.cmake,compile_commands.json} frg/CTestTestfile.cmake
# The picture a check leaves where it was run.
drop shadertool/.frg_check.png .frg_check.png fixit/*/.frg_check.png
# The frame-debugger practice program; the pictures you render with it are yours, and stay.
drop practice/frame-debugger/{practice,practice.exe,Practice.obj}
# Lesson 153's hardware check builds here; its coopmat_report.txt is yours, and stays.
drop tools/verify/coopmat/{coopmat_check,coopmat_check.exe,build153.obj,build.log,shaders.log,windows153.raw,linux153.raw}
# Compiled shaders, wherever they ended up.
while IFS= read -r -d '' f; do drop "${f#./}"; done < <(find . -name '*.spv' -print0)

echo
if (( ! removed )); then echo "  Nothing to clean."
elif [[ -n $dry ]]; then echo "  $removed item(s) would be removed. Run without --dry-run to do it."
else echo "  $removed item(s) removed."
fi
printf '\n  Your work in frg/src, frg/app, Apps/*/Source, Projects/*/Source and shader files was not touched.\n\n'
