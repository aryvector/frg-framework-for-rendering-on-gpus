# Windows environment for the FRG maintainer tools (Git Bash). Source it before every maintainer command:
#     source maintainer/env.sh            (from the repo root; any path to this file works)
# It finds the repo from its own place and the toolchain that maintainer/setup.ps1 made in work/toolchain (git ignores
# work/). MSVC from the Visual Studio Build Tools, Vulkan SDK 1.4.357, lavapipe for Windows (Mesa 25.2.8) as the ONLY
# Vulkan device (learner's choice, 3 December 2026), Python 3.14 venv with Pillow, numpy and Markdown 3.10.
# On Linux: bash, the system's packages (course/docs/LINUX-SETUP.md) and lavapipe; see the branch below.
M="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(dirname "$M")"
if [ "$(uname -s)" = Linux ]; then
    TC="${FRG_TOOLCHAIN:-$REPO/work/toolchain}"
    if [ ! -x "$TC/venv/bin/python3" ]; then
        python3 -m venv "$TC/venv" && "$TC/venv/bin/pip" install -q -r "$M/requirements.txt" || return 1 2>/dev/null || exit 1
    fi
    # The lessons' programs name an SDK's folders and tools as on Windows: links to the system's, and to them again
    # under the names a Windows path makes here ("sdk\Include"). tools/linux/sitecustomize.py translates their commands.
    export VULKAN_SDK="$TC/sdk"
    mkdir -p "$VULKAN_SDK/Bin" "$TC/no-implicit-layers"
    ln -sfn /usr/include "$VULKAN_SDK/Include"; ln -sfn /usr/lib "$VULKAN_SDK/Lib"; ln -sfn /usr/share "$VULKAN_SDK/share"
    for t in glslangValidator glslc spirv-as spirv-dis spirv-opt spirv-val vulkaninfo; do
        ln -sfn "$(command -v "$t")" "$VULKAN_SDK/Bin/$t.exe"
    done
    ln -sfn "$(command -v vulkaninfo)" "$VULKAN_SDK/Bin/vulkaninfoSDK.exe"
    ln -sfn /usr/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json "$VULKAN_SDK/Bin/"
    for t in Include Lib Bin; do ln -sfn "sdk/$t" "$TC/sdk\\$t"; done
    for t in "$VULKAN_SDK"/Bin/*; do ln -sfn "sdk/Bin/${t##*/}" "$TC/sdk\\Bin\\${t##*/}"; done
    export PATH="$TC/venv/bin:$PATH" PYTHONPATH="$M/tools:$M/tools/linux" PYTHONUTF8=1 PYTHONDONTWRITEBYTECODE=1
    VK_DRIVER_FILES="$(ls /usr/share/vulkan/icd.d/lvp_icd*.json | head -1)"
    export VK_DRIVER_FILES VK_IMPLICIT_LAYER_PATH="$TC/no-implicit-layers"
    return 0 2>/dev/null || exit 0
fi
TC="$(cygpath -u "${FRG_TOOLCHAIN:-$REPO/work/toolchain}")"
if [ ! -x "$TC/venv/Scripts/python.exe" ]; then
    echo "maintainer/env.sh: no toolchain in $TC: run maintainer/setup.ps1 first (see maintainer/README.md)" >&2
    return 1 2>/dev/null || exit 1
fi
[ -f "$TC/msvc.sh" ] || "$TC/venv/Scripts/python.exe" "$(cygpath -w "$M/toolchain/msvc_env.py")" "$(cygpath -w "$TC/msvc.sh")"
source "$TC/msvc.sh"
export VULKAN_SDK="${VULKAN_SDK:-C:\\VulkanSDK\\1.4.357.0}"
export PATH="$TC/venv/Scripts:$TC/bin:$(cygpath -u "$VULKAN_SDK")/Bin:$PATH"
export VK_DRIVER_FILES="$(cygpath -w "$TC/mesa-25.2.8/x64/lvp_icd.x86_64.json")"
# No implicit layer (AMD, OBS, Steam) in any run: the loader looks for implicit layer manifests only in an empty folder,
# and says nothing. VK_LOADER_LAYERS_DISABLE='~implicit~' logged a WARNING per layer through the debug messenger, which
# landed in FRG's log and so in kept outputs (fixit 01d, Lesson 10's sim; found 3 Dec); each layer's own
# disable_environment variable left a "duplicate" WARNING for the AMD layer's two manifests. Checked with vulkaninfo.
export VK_IMPLICIT_LAYER_PATH="$(cygpath -w "$TC/no-implicit-layers")"
unset VK_LOADER_LAYERS_DISABLE
export PYTHONUTF8=1
# maintainer/tools (frgpaths and the shared helpers every script imports) and tools/shim: sitecustomize.py keeps '\n'
# line endings, as the tools were written on Linux, so rebuilt pages and kept outputs stay byte-identical; fcntl.py
# stands in for the two flock uses.
export PYTHONPATH="$(cygpath -w "$M/tools");$(cygpath -w "$M/tools/shim")"
# Arguments reach Windows programs as typed: cl's /flags stay flags.
export MSYS_NO_PATHCONV=1 MSYS2_ARG_CONV_EXCL='*'
# no __pycache__ in the course or the reference folder from any run (prep E2, 6 Dec)
export PYTHONDONTWRITEBYTECODE=1
# batch processes on 8 of the 12 logical CPUs, below normal priority when maintainer/tools/LOWPRIO exists (13, 15 Dec)
"$TC/venv/Scripts/python.exe" "$(cygpath -w "$M/tools/lowprio.py")" "$(cat /proc/$$/winpid)" || true
