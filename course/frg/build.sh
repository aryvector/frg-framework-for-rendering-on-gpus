#!/usr/bin/env bash
# build.sh - compile your app in app/main.cpp. No tests.
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1
. ./EngineEnv.sh
frg_find_compiler || exit 1
frg_find_vulkan || exit 1
frg_engine_sources src
if (( ! ${#FRG_ENGINE_SRC[@]} )); then
    cat <<'TEXT'

  Nothing to build yet - frg/src/ contains no .cpp files.

  The app in app/main.cpp needs the library you are writing. Start
  with lesson 01: open lessons/01-unique-handle.html and run
    frg/TestEngine.sh 1

TEXT
    exit 1
fi
echo "building app with $FRG_CXX..."
if frg_compile build/objects-app build/app.log "${FRG_FLAGS[@]}" -Iinclude -isystem third_party "${FRG_VK[@]}" -- app/main.cpp "${FRG_ENGINE_SRC[@]}" &&
   "$FRG_CXX" "${FRG_OBJS[@]}" -o build/FrgApp "${FRG_LINK[@]}" >> build/app.log 2>&1; then
    echo "built build/FrgApp"
    exit 0
fi
echo
grep -q 'undefined reference' build/app.log && echo "Not implemented yet - see frg/build/app.log"
grep -E 'error|undefined reference' build/app.log
exit 1
