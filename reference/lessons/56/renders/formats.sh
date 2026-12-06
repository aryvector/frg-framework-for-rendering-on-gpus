#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Which of the formats Lesson 56's apps consider may be a storage image, a blit's source and a blit's destination on
# this GPU (optimal tiling), from vulkaninfo:  bash formats.sh > formats.out
vulkaninfo --summary 2>/dev/null | grep -E "deviceName|apiVersion|driverInfo" | sed 's/^[[:space:]]*//'
vulkaninfo --show-formats 2>/dev/null | awk '
    /^Common Format Group/ { names = ""; inopt = 0 }
    /^\tFORMAT_/ { names = names " " substr($1, 8) }
    /optimalTilingFeatures/ { inopt = 1; s = "no"; bs = "no"; bd = "no"; next }
    inopt && /FORMAT_FEATURE_2_STORAGE_IMAGE_BIT/ { s = "yes" }
    inopt && /FORMAT_FEATURE_2_BLIT_SRC_BIT/ { bs = "yes" }
    inopt && /FORMAT_FEATURE_2_BLIT_DST_BIT/ { bd = "yes" }
    inopt && /bufferFeatures/ {
        inopt = 0; n = split(names, f, " ")
        for (i = 1; i <= n; i++)
            if (f[i] ~ /^(R8G8B8A8_UNORM|R8G8B8A8_SRGB|B8G8R8A8_UNORM|B8G8R8A8_SRGB|R32_UINT)$/)
                printf "%-16s storage image: %-3s  blit source: %-3s  blit destination: %s\n", f[i], s, bs, bd
    }' | sort
