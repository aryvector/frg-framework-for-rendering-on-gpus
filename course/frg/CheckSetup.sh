#!/usr/bin/env bash
# CheckSetup.sh - report what is installed, before you try to build. Run this first if anything is not working.
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1
. ./EngineEnv.sh

printf '\nFRG setup check\n===============\n\n'
echo "Other tools on PATH:"
missing=
tool() {
    if command -v "$1" >/dev/null; then printf '  %-17s yes\n' "$1"; else printf '  %-17s NO  (%s)\n' "$1" "$2"; missing=yes; fi
}
[[ -n ${VULKAN_SDK:-} && -d $VULKAN_SDK/bin ]] && export PATH="$VULKAN_SDK/bin:$PATH"
tool cmake "needed for shadertool and OpenCourse"
tool glslangValidator "shadertool only"
echo

compiler=$(frg_find_compiler) && ready=yes || ready=
[[ -n $ready ]] && frg_find_compiler >/dev/null
if [[ -n ${VULKAN_SDK:-} ]]; then echo "VULKAN_SDK = $VULKAN_SDK"; else echo "Vulkan: from the system's packages"; fi
if [[ -z $ready ]]; then
    echo "  vulkan.h  not checked: that needs a C++ compiler"
elif frg_find_vulkan >/dev/null; then
    echo "  vulkan.h  found"
    if [[ " ${FRG_VK[*]} " == *" -DFRG_HAS_SHADERC=1 "* ]]; then
        echo "  shaderc   found"
    else
        echo "  shaderc   NOT FOUND (Lesson 21 on: compiling GLSL while your program runs)"; missing=yes
    fi
else
    echo "  vulkan.h  NOT FOUND"; missing=yes
fi
validation=
for layers in "${VULKAN_SDK:+$VULKAN_SDK/share/vulkan/explicit_layer.d}" {/usr/local/share,/usr/share,/etc}/vulkan/explicit_layer.d; do
    [[ -n $layers && -f $layers/VkLayer_khronos_validation.json ]] && validation=yes
done
if [[ -n $validation ]]; then echo "  validation layer  found"; else echo "  validation layer  NOT FOUND"; missing=yes; fi
echo

echo "Vulkan devices:"
if ! command -v vulkaninfo >/dev/null; then
    echo "  not checked: vulkaninfo is not on PATH (your system's vulkan-tools package has it)."; missing=yes
elif ! vulkaninfo --summary 2>/dev/null | grep deviceName; then
    echo "  NONE. Without a Vulkan driver every GPU test is skipped: see docs/LINUX-SETUP.md,"
    echo '  "If something still fails" (VK_ERROR_INCOMPATIBLE_DRIVER).'
fi
echo

echo "Now trying to locate a compiler:"
echo "$compiler"
echo
if [[ -n $missing || -z $ready ]]; then
    printf 'What is missing comes with:\n\n    %s\n\n' "$(frg_install_command)"
fi
if [[ -n $ready ]]; then echo "Result: ready to build with $(basename "$FRG_CXX")"; else echo "Result: no compiler available yet"; fi
echo
# A report that ran to the end succeeded, whatever it found.
exit 0
