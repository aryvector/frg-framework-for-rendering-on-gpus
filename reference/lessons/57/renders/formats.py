"""What Lesson 57's apps need of the course's GPU, from the Vulkan SDK's vulkaninfo:
    python formats.py > formats.out
R8G8B8A8_UNORM, optimal tiling: a storage image (both apps), sampled with linear filtering (App A's sky), a colour
attachment (App B's target), a blit's source and destination; R32_UINT as a vertex attribute (App B's counts); the
limits the shaders depend on.
Run on Windows 11 with the Vulkan SDK 1.4.357 (its loader and vulkaninfo) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7,
256 bits)`, the only Vulkan device."""
import re, subprocess, sys


def vulkaninfo(*args):
    return subprocess.run(['vulkaninfo', *args], capture_output=True, text=True, errors='replace').stdout


for l in vulkaninfo('--summary').splitlines():
    if re.search('deviceName|apiVersion|driverInfo', l):
        print(l.strip())

# vulkaninfo --show-formats lists groups of formats that share their features: the formats, then each tiling's
# features, then the buffer's.
out, names, part = set(), [], None
feats = {'optimal': set(), 'buffer': set()}
for l in vulkaninfo('--show-formats').splitlines() + ['']:
    if l.startswith('Common Format Group'):
        names, part, feats = [], None, {'optimal': set(), 'buffer': set()}
    elif l.startswith('\tFORMAT_'):
        names.append(l.strip()[len('FORMAT_'):])
    elif 'optimalTilingFeatures' in l: part = 'optimal'
    elif 'bufferFeatures' in l: part = 'buffer'
    elif 'linearTilingFeatures' in l: part = None
    elif l.startswith('\t\tFORMAT_FEATURE_2_') and part:
        feats[part].add(l.strip()[len('FORMAT_FEATURE_2_'):])
    elif l == '' and part == 'buffer':
        yes = lambda f, p='optimal': 'yes' if f in feats[p] else 'no'
        if 'R8G8B8A8_UNORM' in names:
            out.add(f'R8G8B8A8_UNORM  storage image: {yes("STORAGE_IMAGE_BIT")}  linear filtering: '
                    f'{yes("SAMPLED_IMAGE_FILTER_LINEAR_BIT")}  colour attachment: {yes("COLOR_ATTACHMENT_BIT")}  '
                    f'blit source: {yes("BLIT_SRC_BIT")}  blit destination: {yes("BLIT_DST_BIT")}')
        if 'R32_UINT' in names:
            out.add(f'R32_UINT        vertex attribute: {yes("VERTEX_BUFFER_BIT", "buffer")}')
        part = None
print('\n'.join(sorted(out)))

limits = set()
for l in vulkaninfo().splitlines():
    if re.match(r'^\s*(maxComputeSharedMemorySize|maxComputeWorkGroupInvocations|subTexelPrecisionBits)\s*=', l):
        limits.add(l.strip())
print('\n'.join(sorted(limits)))
