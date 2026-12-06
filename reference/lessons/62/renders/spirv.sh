#!/usr/bin/env bash
# Lesson 62: the two apps' compute shaders (the maintainer's answer files, as after their last step), compiled for
# Vulkan 1.3 as the framework compiles them: the SPIR-V version, the instructions the checks look for, and the
# extensions and capabilities each compiles to.   bash spirv.sh > spirv.out
set -eu
[ -f /opt/vulkan14/env.sh ] && source /opt/vulkan14/env.sh
HERE=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$B/a" > /dev/null
python3 /home/you/frgtools/unmark.py "$HERE/../answer/b" "$B/b" > /dev/null
for s in a/Source/Shaders/sparkle.comp b/Source/Shaders/occupancy.comp; do
    glslangValidator -V --target-env vulkan1.3 "$B/$s" -o "$B/s.spv" > /dev/null
    spirv-dis "$B/s.spv" > "$B/s.txt"
    printf '%s: SPIR-V %s\n' "$(basename "$s")" "$(grep -m1 -o 'Version: [0-9.]*' "$B/s.txt" | cut -d' ' -f2)"
    for op in OpGroupNonUniformFMax OpGroupNonUniformIAdd OpGroupNonUniformAny OpGroupNonUniformElect OpControlBarrier OpAtomicIAdd; do
        n=$(grep -c " $op " "$B/s.txt" || true)
        [[ $n -gt 0 ]] && printf '  %-24s %s\n' "$op" "$n"
    done
    printf '  extensions:%s\n' "$(grep -o 'OpSourceExtension "[^"]*"' "$B/s.txt" | cut -d'"' -f2 | sed 's/^/ /' | tr -d '\n')"
    printf '  capabilities:%s\n' "$(grep -o 'OpCapability [A-Za-z]*' "$B/s.txt" | cut -d' ' -f2 | sed 's/^/ /' | tr -d '\n')"
done
rm -rf "$B"
