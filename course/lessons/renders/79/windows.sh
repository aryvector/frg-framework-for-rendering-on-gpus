#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
# Lesson 79, Step 11: what could be checked of the Windows half on Linux, with MinGW's cross compiler.
#   bash windows.sh COURSE > windows.out 2>&1      (COURSE: the course folder, holding frg/)
# Nothing here runs a Windows program: the two files are compiled to objects for Windows, not linked, not run.
set -u
C=$1; D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d); X=x86_64-w64-mingw32-g++-posix
VK=/opt/vulkan14/include   # the Vulkan 1.4.357 headers of the maintainer machine
$X --version | head -1
echo "== 1. the answer, compiled for Windows (-c: an object, not linked)"
$X -std=c++20 -c -I "$C/frg/include" -I "$C/frg/src/GpuMemory" -I "$VK" "${MAINTAINERS}/lessons/79/answer/src/GpuMemory/ExternalMemory.cpp" -o "$B/a.o" 2>&1 | grep -c 'error' | sed 's/^/errors: /'
echo "object made: $([ -s "$B/a.o" ] && echo yes || echo no)"
echo "== 2. the tests, compiled for Windows (-c: an object, not linked)"
$X -std=c++20 -c -I "$C/frg/include" -I "$C/frg/third_party" -I "$C/frg/tests" -I "$VK" "$C/frg/tests/Test79ExternalMemory.cpp" -o "$B/t.o" 2>&1 | grep -c 'error' | sed 's/^/errors: /'
echo "object made: $([ -s "$B/t.o" ] && echo yes || echo no)"
echo "== 3. windows.h (WIN32_LEAN_AND_MEAN and NOMINMAX defined first): a variable named near"
printf '#define WIN32_LEAN_AND_MEAN\n#define NOMINMAX\n#include <windows.h>\nconst bool near = true;\n' > "$B/near.cpp"
$X -std=c++20 -fsyntax-only "$B/near.cpp" 2>&1 | grep -E 'error|warning' | sed "s#$B/##"
echo "== 4. the same, named far"
printf '#define WIN32_LEAN_AND_MEAN\n#define NOMINMAX\n#include <windows.h>\nconst bool far = true;\n' > "$B/far.cpp"
$X -std=c++20 -fsyntax-only "$B/far.cpp" 2>&1 | grep -E 'error|warning' | sed "s#$B/##"
echo "== 5. MinGW's windows.h without NOMINMAX, in C++: are min and max macros?"
printf '#include <windows.h>\n#ifdef min\n#error min is a macro\n#endif\n#ifdef max\n#error max is a macro\n#endif\n' > "$B/minmax.cpp"
$X -std=c++20 -fsyntax-only "$B/minmax.cpp" 2>&1 | grep -cE "error|warning" | sed "s/^/diagnostics (0: neither is a macro): /"
echo "== 6. a build that defines both already (-DWIN32_LEAN_AND_MEAN -DNOMINMAX), a plain #define of each"
printf '#define WIN32_LEAN_AND_MEAN\n#define NOMINMAX\nint main() {}\n' > "$B/redef.cpp"
g++ -DWIN32_LEAN_AND_MEAN -DNOMINMAX -fsyntax-only "$B/redef.cpp" 2>&1 | grep -E 'error|warning' | sed "s#$B/##"
echo "== 7. the same build, each #define inside #ifndef"
printf '#ifndef WIN32_LEAN_AND_MEAN\n#define WIN32_LEAN_AND_MEAN\n#endif\n#ifndef NOMINMAX\n#define NOMINMAX\n#endif\nint main() {}\n' > "$B/guarded.cpp"
g++ -DWIN32_LEAN_AND_MEAN -DNOMINMAX -fsyntax-only "$B/guarded.cpp" 2>&1 | grep -cE 'error|warning' | sed 's/^/diagnostics: /'
rm -rf "$B"
