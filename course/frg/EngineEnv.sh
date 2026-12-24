# EngineEnv.sh - read by every .sh script that compiles your framework (". frg/EngineEnv.sh"); not run on its own.
# The Linux twin of FindCompiler.bat and EngineEnv.bat: one place that says which compiler builds, where the Vulkan
# headers are, and how a list of .cpp files becomes objects.
#
#   frg_find_compiler       FRG_CXX: $CXX if it is set, else g++, else clang++. Says what to install, and fails, without one.
#   frg_find_vulkan         FRG_VK (compiler flags) and FRG_LINK (linker flags): Vulkan, and shaderc if it is installed.
#   frg_engine_sources DIR  FRG_ENGINE_SRC: every .cpp in DIR and in each of its module folders (DIR/Core/Log.cpp).
#   frg_compile ...         see below.

export LC_ALL=C.UTF-8      # the compiler's and the linker's messages in English, as MissingReport reads them

# The command that installs everything the course needs, for this system's package manager.
frg_install_command() {
    if command -v pacman >/dev/null; then
        echo "sudo pacman -S --needed base-devel cmake glslang spirv-tools shaderc glfw vulkan-headers vulkan-icd-loader vulkan-validation-layers vulkan-tools vulkan-swrast"
    elif command -v apt >/dev/null; then
        echo "sudo apt install build-essential cmake glslang-tools spirv-tools libshaderc-dev libglfw3-dev libvulkan-dev vulkan-validationlayers vulkan-tools mesa-vulkan-drivers"
    elif command -v dnf >/dev/null; then
        echo "sudo dnf install gcc-c++ cmake glslang spirv-tools libshaderc-devel glfw-devel vulkan-headers vulkan-loader-devel vulkan-validation-layers vulkan-tools mesa-vulkan-drivers"
    else
        echo "see docs/LINUX-SETUP.md for the list of packages"
    fi
}

frg_find_compiler() {
    local c
    FRG_CXX=
    for c in "${CXX:-}" g++ clang++; do
        if [[ -n $c ]] && command -v "$c" >/dev/null; then FRG_CXX=$c; break; fi
    done
    if [[ -z $FRG_CXX ]]; then
        printf '\n  No C++ compiler found. Install one, with the rest of what the course needs:\n\n    %s\n\n' "$(frg_install_command)"
        return 1
    fi
    if ! printf '#include <version>\n#if !defined(__cpp_lib_format)\n#error\n#endif\n' | "$FRG_CXX" -std=c++20 -E -x c++ - >/dev/null 2>&1; then
        printf '\n  %s is too old for the course: it has no std::format (C++20). GCC 13 or newer has it.\n\n' "$FRG_CXX"
        return 1
    fi
    echo "  compiler: $(command -v "$FRG_CXX")"
}

# With VULKAN_SDK set (LunarG's SDK, after its setup-env.sh), that SDK; else the system's packages.
frg_find_vulkan() {
    local lib sdk=${VULKAN_SDK:-}
    FRG_VK=() FRG_LINK=()
    if [[ -n $sdk && -f $sdk/include/vulkan/vulkan.h ]]; then
        FRG_VK=(-isystem "$sdk/include")
        FRG_LINK=(-L "$sdk/lib" "-Wl,-rpath,$sdk/lib")
        export PATH="$sdk/bin:$PATH"
    elif ! echo '#include <vulkan/vulkan.h>' | "$FRG_CXX" -E -x c++ - >/dev/null 2>&1; then
        printf '\n  Cannot find the Vulkan headers.\n\n'
        [[ -n $sdk ]] && printf '  VULKAN_SDK is set to: %s\n  but there is no include/vulkan/vulkan.h under it.\n\n' "$sdk"
        printf '  Install them, with the rest of what the course needs:\n\n    %s\n\n' "$(frg_install_command)"
        return 1
    fi
    FRG_LINK+=(-lvulkan)
    # Runtime GLSL compilation (Lesson 21) uses shaderc. Without it everything else builds.
    if echo '#include <shaderc/shaderc.hpp>' | "$FRG_CXX" "${FRG_VK[@]}" -E -x c++ - >/dev/null 2>&1; then
        for lib in shaderc_shared shaderc; do
            if echo 'int main() {}' | "$FRG_CXX" -x c++ - "${FRG_LINK[@]}" "-l$lib" -o /dev/null 2>/dev/null; then
                FRG_VK+=(-DFRG_HAS_SHADERC=1); FRG_LINK+=("-l$lib"); break
            fi
        done
    fi
    return 0
}

frg_engine_sources() {
    shopt -s nullglob
    FRG_ENGINE_SRC=("$1"/*.cpp "$1"/*/*.cpp)
    shopt -u nullglob
}

# The warning level every script uses. A function that a header declares and nobody has written yet is left to the list of
# missing functions, and the tests' own unused helpers are not yours to fix.
FRG_FLAGS=(-std=c++20 -g -Wall -Wno-unused-function)

# frg_compile <objects folder> <log> <flags...> -- <sources...>
# Compiles the sources side by side into <objects folder> and sets FRG_OBJS. A source is compiled again only when it, a
# header it includes or the flags have changed since its object was made: each object's .seen file holds the time and size
# of every file it was made from, so an older file put in a newer one's place counts as a change too. The log holds every source's messages, those of
# the objects that were kept too. Fails if a source does not compile. Give relative paths, always from the same folder.
frg_compile() {
    local dir=${1:?} log=${2:?} flags=() src obj jobs memory; shift 2
    while [[ $1 != -- ]]; do flags+=("$1"); shift; done; shift
    mkdir -p "$dir"
    if [[ ! -f $dir/flags || $(<"$dir/flags") != "$FRG_CXX ${flags[*]}" ]]; then
        rm -f "${dir:?}"/*.o "${dir:?}"/*.d "${dir:?}"/*.log "${dir:?}"/*.seen
        printf '%s' "$FRG_CXX ${flags[*]}" > "$dir/flags"
    fi
    # One compiler per CPU, but no more than one per free gigabyte of memory.
    jobs=$(nproc); memory=$(awk '/^MemAvailable/ {print int($2 / 1048576)}' /proc/meminfo)
    (( memory < jobs )) && jobs=$(( memory > 1 ? memory : 1 ))
    FRG_OBJS=()
    for src; do
        obj=$dir/${src//\//_}.o
        FRG_OBJS+=("$obj")
        [[ -f $obj && -f ${obj%.o}.seen && $(frg_seen "$obj") == "$(<"${obj%.o}.seen")" ]] && continue
        rm -f "$obj" "${obj%.o}.seen"
        while (( $(jobs -rp | wc -l) >= jobs )); do wait -n; done
        {
            start=$EPOCHREALTIME
            "$FRG_CXX" "${flags[@]}" -MMD -c "$src" -o "$obj" > "${obj%.o}.log" 2>&1 && frg_seen "$obj" "$start" > "${obj%.o}.seen"
        } &
    done
    wait
    for obj in "${FRG_OBJS[@]}"; do cat "${obj%.o}.log"; done > "$log"
    for obj in "${FRG_OBJS[@]}"; do [[ -f $obj ]] || return 1; done
}

# frg_seen <object> [start]: the time and size of every file the object was made from. With a start time, nothing is said if
# one of them was saved after it: the compiler may have read it before the save.
frg_seen() {
    local deps
    read -r -d '' -a deps < <(sed -e 's/^[^:]*://' -e 's/\\$//' "${1%.o}.d")
    [[ -n ${2:-} && -n $(find "${deps[@]}" -newermt "@$2" -print -quit) ]] && return
    stat -c '%y %s %n' "${deps[@]}" 2>&1
}

# frg_show_warnings <log>: warnings are shown even when the build succeeds. "used but never defined" is left out: it means
# a body not written yet, which the list of missing functions already says.
frg_show_warnings() {
    local n
    grep 'warning:' "$1" | grep -v 'used but never defined' | sort -u > "$1.warnings"
    n=$(wc -l < "$1.warnings")
    (( n )) || return 0
    echo "  $n compiler warning(s); up to five of them:"
    head -5 "$1.warnings"
    echo "  All of them in $1"
}

# frg_cmake <source folder> <build folder>: configures and builds, Release. A build folder made for another place (a course
# folder that was moved, or copied from Windows) is made again: CMake refuses it.
frg_cmake() {
    local source build=${2:?}
    source=$(cd "$1" && pwd) || return 1
    if [[ -f $build/CMakeCache.txt ]] && ! grep -qxF "CMAKE_HOME_DIRECTORY:INTERNAL=$source" "$build/CMakeCache.txt"; then
        rm -r "${build:?}"
    fi
    cmake -S "$source" -B "$build" -DCMAKE_BUILD_TYPE=Release && cmake --build "$build" --parallel "$(nproc)"
}
