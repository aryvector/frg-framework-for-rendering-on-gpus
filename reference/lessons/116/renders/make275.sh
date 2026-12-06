#!/usr/bin/env bash
# Lesson 116, Step 3: measure116.cpp once more, under the older validation layer 1.3.275 (the system's library, named
# by its full path in a manifest made here), to show what that layer said of case 5. The headers and the loader are
# 1.4.357's, as in make.sh.  bash make275.sh > make275.out 2>&1
set -eu
. /opt/vulkan14/env.sh
D=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d); mkdir "$B/layer"
OLD=/usr/lib/x86_64-linux-gnu/libVkLayer_khronos_validation.so
sed "s|\"library_path\": \"libVkLayer_khronos_validation.so\"|\"library_path\": \"$OLD\"|" \
    /usr/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json.system-1.3.275 > "$B/layer/VkLayer_khronos_validation.json"
export VK_LAYER_PATH=$B/layer
# Which layer the loader finds now: its name and the version it reports.
cat > "$B/which.cpp" <<'CPP'
#include <vulkan/vulkan.h>
#include <cstdio>
#include <vector>
int main()
{
    uint32_t n = 0u;
    vkEnumerateInstanceLayerProperties(&n, nullptr);
    std::vector<VkLayerProperties> layers(n);
    vkEnumerateInstanceLayerProperties(&n, layers.data());
    for (const VkLayerProperties& l : layers)
        std::printf("layer found: %s, version %u.%u.%u\n", l.layerName, VK_API_VERSION_MAJOR(l.specVersion),
                    VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
}
CPP
g++ -std=c++20 "$B/which.cpp" -o "$B/which" -lvulkan
"$B/which" 2>&1 | grep -v 'Loader Message'
echo "its library: $(grep -o '"library_path": "[^"]*"' "$B/layer/VkLayer_khronos_validation.json")"
g++ -std=c++20 -O1 "$D/measure116.cpp" -o "$B/m116" -lvulkan -lshaderc -pthread
"$B/m116" "$B" 2> "$B/words" | grep -v 'Loader Message'
echo "what the layer said (the program's standard error):"
grep -v 'Loader Message' "$B/words" || true
rm -rf "$B"
