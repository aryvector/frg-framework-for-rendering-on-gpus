"""The course's GPU's memory types, as the Vulkan SDK's vulkaninfo prints them: the heaps and the types, each type's
property flags. Step 7 and Step 18 cite it: one memory type, host-coherent, so no run here can show a missing host read
barrier or invalidate.
    python memory.py > memory.out
Run on Windows 11 with the Vulkan SDK 1.4.357 (its vulkaninfo) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`,
the only Vulkan device."""
import subprocess

text = subprocess.run(['vulkaninfo'], capture_output=True, text=True, encoding='utf-8', errors='replace').stdout
lines = text.splitlines()
first = next(i for i, l in enumerate(lines) if l.startswith('VkPhysicalDeviceMemoryProperties'))
for l in lines[first:]:
    print(l)
    if l.strip().startswith('usable for:'):
        break
