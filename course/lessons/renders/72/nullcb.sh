#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 72, Step 11: a vkCmd* call given VK_NULL_HANDLE as its command buffer, through the Vulkan loader the course
# runs with (env.sh sourced: loader 1.4.357). bash nullcb.sh > nullcb.out
set -u
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
g++ -std=c++20 -O1 "$D/nullcb.cpp" -o "$B/nullcb" -lvulkan 2> "$B/build.log" || { cat "$B/build.log"; rm -rf "$B"; exit 1; }
"$B/nullcb" > "$B/out" 2> "$B/err"; code=$?
cat "$B/out"
echo "exit code: $code"
echo "what it wrote to stderr:"
sed 's/^/    /' "$B/err"
rm -rf "$B"
