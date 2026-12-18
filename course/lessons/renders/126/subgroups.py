"""Lesson 126, Step 15: what the course's GPU says about its subgroups, as the Vulkan SDK's vulkaninfo prints it.
    python subgroups.py > subgroups.out      (vulkaninfo on the PATH: the Vulkan SDK's Bin folder)
Prints the device's name and the lines of VkPhysicalDeviceVulkan11Properties from subgroupSize to the last subgroup
operation. Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, the only Vulkan device."""
import subprocess

text = subprocess.run(['vulkaninfo'], capture_output=True, text=True, check=True).stdout
lines = [l.rstrip() for l in text.splitlines()]
print(next(l.strip() for l in lines if l.strip().startswith('deviceName')))
start = next(i for i, l in enumerate(lines) if l.strip().startswith('subgroupSize'))
end = next(i for i in range(start, len(lines)) if lines[i].strip().startswith('subgroupQuadOperationsInAllStages'))
for l in lines[start:end]:
    print(l.strip() if '=' in l or ':' in l else '    ' + l.strip())
