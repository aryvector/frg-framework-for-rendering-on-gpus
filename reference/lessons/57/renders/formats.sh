#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# What Lesson 57's apps need of the course's GPU, from vulkaninfo:  bash formats.sh > formats.out
# R8G8B8A8_UNORM, optimal tiling: a storage image (both apps), sampled with linear filtering (App A's sky), a colour
# attachment (App B's target, headless), a blit's source and destination; R32_UINT as a vertex attribute (App B's counts);
# the limits the shaders depend on.
vulkaninfo --summary 2>/dev/null | grep -E "deviceName|apiVersion|driverInfo" | sed 's/^[[:space:]]*//'
vulkaninfo --show-formats 2>/dev/null | awk '
    /^Common Format Group/ { names = ""; inopt = 0; inbuf = 0 }
    /^\tFORMAT_/ { names = names " " substr($1, 8) }
    /optimalTilingFeatures/ { inopt = 1; s = "no"; f = "no"; c = "no"; bs = "no"; bd = "no"; next }
    inopt && /FORMAT_FEATURE_2_STORAGE_IMAGE_BIT$/ { s = "yes" }
    inopt && /FORMAT_FEATURE_2_SAMPLED_IMAGE_FILTER_LINEAR_BIT/ { f = "yes" }
    inopt && /FORMAT_FEATURE_2_COLOR_ATTACHMENT_BIT$/ { c = "yes" }
    inopt && /FORMAT_FEATURE_2_BLIT_SRC_BIT/ { bs = "yes" }
    inopt && /FORMAT_FEATURE_2_BLIT_DST_BIT/ { bd = "yes" }
    inopt && /bufferFeatures/ { inopt = 0; inbuf = 1; v = "no"; next }
    inbuf && /FORMAT_FEATURE_2_VERTEX_BUFFER_BIT/ { v = "yes" }
    inbuf && /^$/ {
        inbuf = 0; n = split(names, fs, " ")
        for (i = 1; i <= n; i++) {
            if (fs[i] == "R8G8B8A8_UNORM")
                printf "R8G8B8A8_UNORM  storage image: %s  linear filtering: %s  colour attachment: %s  blit source: %s  blit destination: %s\n", s, f, c, bs, bd
            if (fs[i] == "R32_UINT")
                printf "R32_UINT        vertex attribute: %s\n", v
        }
    }' | sort -u
vulkaninfo 2>/dev/null | grep -E "^\s*(maxComputeSharedMemorySize|maxComputeWorkGroupInvocations|subTexelPrecisionBits)\s*=" | sed 's/^[[:space:]]*//' | sort -u
