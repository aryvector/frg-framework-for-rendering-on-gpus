# Lessons 76 and 79 only (learner, 13 Dec 2026): the AMD Radeon RX 9070 XT as the ONLY Vulkan device, because lavapipe
# has no sparse binding (76) and no external memory (79). Everything else as env.sh (no implicit layers either).
# The manifest is the AMD driver package's own; a driver update moves it, so it is looked up, newest first.
source "$(dirname "${BASH_SOURCE[0]}")/env.sh" || return 1
if [ "$(uname -s)" = Linux ]; then   # Mesa's RADV
    VK_DRIVER_FILES="$(ls /usr/share/vulkan/icd.d/radeon_icd*.json | head -1)"; export VK_DRIVER_FILES
    return 0 2>/dev/null || exit 0
fi
AMD_JSON="$(ls -t /c/Windows/System32/DriverStore/FileRepository/*/amd-vulkan64.json 2>/dev/null | head -1)"
if [ -z "$AMD_JSON" ]; then
    echo "maintainer/env-amd.sh: no AMD Vulkan driver (amd-vulkan64.json) in the DriverStore" >&2
    return 1 2>/dev/null || exit 1
fi
export VK_DRIVER_FILES="$(cygpath -w "$AMD_JSON")"
