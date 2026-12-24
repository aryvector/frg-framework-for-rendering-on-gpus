"""Lesson 115: which Vulkan functions the Vulkan loader, vulkan-1.dll, exports by name: vkGetDeviceProcAddr, the five
the app loads through it (DeviceFunctions), and the two more Lesson 116 loads. MSVC's dumpbin lists the exports.
    python loader.py > loader.out
Run from a Developer Command Prompt (dumpbin on the PATH), on Windows 11 with MSVC 19.51 and the Vulkan SDK 1.4.357's
loader installed in C:\\Windows\\System32."""
import os, re, subprocess, sys

if os.name == 'nt':
    dll = os.path.join(os.environ.get('SystemRoot', 'C:\\Windows'), 'System32', 'vulkan-1.dll')
    text = subprocess.run(['dumpbin', '/nologo', '/exports', dll], capture_output=True, text=True, check=True).stdout
    names = set(re.findall(r'^\s+\d+\s+[0-9A-F]+\s+[0-9A-F]+\s+(vk\w+)', text, re.M))
    version = subprocess.run(['powershell', '-NoProfile', '-Command', f"(Get-Item '{dll}').VersionInfo.ProductVersion"],
                             capture_output=True, text=True).stdout.strip()
else:   # binutils' nm lists what the loader exports
    dll = re.search(r'libvulkan\.so\.1 .*=> (\S+)', subprocess.run(['ldconfig', '-p'], capture_output=True, text=True).stdout)[1]
    names = set(re.findall(r' T (vk\w+)', subprocess.run(['nm', '-D', dll], capture_output=True, text=True, check=True).stdout))
    version = os.path.realpath(dll).split('.so.')[1]
print(f'the loader: {dll}, version {version}, {len(names)} functions exported by name')
for f in ['vkGetDeviceProcAddr', 'vkGetAccelerationStructureBuildSizesKHR', 'vkCreateAccelerationStructureKHR',
          'vkDestroyAccelerationStructureKHR', 'vkCmdBuildAccelerationStructuresKHR',
          'vkGetAccelerationStructureDeviceAddressKHR', 'vkCmdWriteAccelerationStructuresPropertiesKHR',
          'vkCmdCopyAccelerationStructureKHR']:
    print(f'  {f}: {"exported" if f in names else "not exported"}')
