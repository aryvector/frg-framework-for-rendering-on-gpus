"""Lesson 83: what the course's GPU and validation layer offer for this lesson's two apps, from vulkaninfo.
    python features.py > features.out
Run on Windows 11 with the Vulkan SDK 1.4.357 (its vulkaninfo and validation layer 1.4.357) and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import re, subprocess

V = subprocess.run(['vulkaninfo'], capture_output=True, text=True, encoding='utf-8', errors='replace').stdout.splitlines()

def first(pattern, after=0):
    """The first line that matches, with spaces squeezed, and the `after` lines that follow it."""
    for i, line in enumerate(V):
        if re.search(pattern, line):
            return [re.sub(r'  +', ' ', l.strip()) for l in V[i:i + 1 + after]]
    return []

print(*first(r'deviceName'))
print(*first(r'apiVersion'))
print(*first(r'VK_LAYER_KHRONOS_validation'))
for f in ('multiDrawIndirect', 'drawIndirectFirstInstance', 'drawIndirectCount', 'maxDrawIndirectCount',
          'VK_EXT_multi_draw', 'maxMultiDrawCount', 'multiDraw'):
    print(*first(rf'^\s*{f}\b'))
for f in ('framebufferColorSampleCounts', 'framebufferDepthSampleCounts'):
    print(' '.join(first(f, int(first(f)[0].split()[-1]))) + ' ')   # "count = N", then N lines
# The memory types: a transient attachment saves memory only where one of them is lazily allocated.
print(*first(r'memoryTypes: count'))
at = next(i for i, l in enumerate(V) if 'memoryTypes: count' in l)
print(' '.join(sorted({l.strip() for l in V[at:at + 9] if 'MEMORY_PROPERTY' in l})) + ' ')
print('memory types with MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT:', sum('MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT' in l for l in V))
