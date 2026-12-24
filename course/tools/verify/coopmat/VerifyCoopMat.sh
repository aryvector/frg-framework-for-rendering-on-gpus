#!/usr/bin/env bash
# VerifyCoopMat.sh - Lesson 153's cooperative path, on your GPU: build, run, report.
#
# It finds your compiler the way frg/build.sh does, compiles the two shaders with glslangValidator, builds build153.cpp,
# runs it, and saves the report to coopmat_report.txt beside this file. Exit code 0: everything passed.
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1
. ../../../frg/EngineEnv.sh
printf '\nLesson 153 - the cooperative-matrix check\n\n'
frg_find_compiler && frg_find_vulkan || exit 2
if ! printf '#include <vulkan/vulkan.h>\n#ifndef VK_KHR_cooperative_matrix\n#error\n#endif\n' | "$FRG_CXX" "${FRG_VK[@]}" -E -x c++ - >/dev/null 2>&1; then
    printf '\n  These Vulkan headers are too old for cooperative matrices: 1.3.255 or newer is needed.\n\n'
    exit 2
fi
command -v glslangValidator >/dev/null || { printf '\n  glslangValidator is not installed:\n\n    %s\n\n' "$(frg_install_command)"; exit 2; }

# The shaders, compiled here: clean.sh removes .spv files as build output, so none are shipped.
echo "  compiling the shaders ..."
val=yes; command -v spirv-val >/dev/null || val=
: > shaders.log
for s in portable coopmat; do
    if ! glslangValidator -V --target-env vulkan1.3 $s.comp -o $s.spv >> shaders.log 2>&1 ||
       { [[ -n $val ]] && ! spirv-val --target-env vulkan1.3 $s.spv >> shaders.log 2>&1; }; then
        printf '\n  A shader did not compile or validate. shaders.log has the messages:\n\n'
        cat shaders.log
        exit 2
    fi
done
if [[ -n $val ]]; then echo "  both shaders compiled, and spirv-val found nothing wrong"
else echo "  both shaders compiled; spirv-val is not installed, so they were not validated"; fi

echo "  building coopmat_check with $FRG_CXX ..."
if ! "$FRG_CXX" -std=c++20 -O2 -Wall "${FRG_VK[@]}" build153.cpp -o coopmat_check "${FRG_LINK[@]}" > build.log 2>&1; then
    printf '\n  The build failed. These messages are exactly what is needed. From build.log:\n\n'
    cat build.log
    exit 2
fi
printf '  running it ...\n\n'
./coopmat_check linux153 > coopmat_report.txt 2>&1
rc=$?
cat coopmat_report.txt
printf '\n  The report is saved in %s/coopmat_report.txt\n' "$PWD"
if (( rc )); then echo "  Exit code $rc: the report above names each check that failed."; else echo "  Exit code 0: every check passed."; fi
echo
exit $rc
