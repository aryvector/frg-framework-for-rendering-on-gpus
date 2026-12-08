"""Which of the formats Lesson 56's apps consider may be a storage image, a blit's source and a blit's destination on
this GPU (optimal tiling), from the Vulkan SDK's vulkaninfo.
    python formats.py > formats.out
Run on Windows 11 with the Vulkan SDK 1.4.357 (its loader and vulkaninfo) and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import re, subprocess, sys

WANTED = {'R8G8B8A8_UNORM', 'R8G8B8A8_SRGB', 'B8G8R8A8_UNORM', 'B8G8R8A8_SRGB', 'R32_UINT'}


def vulkaninfo(*args):
    return subprocess.run(['vulkaninfo', *args], capture_output=True, text=True, errors='replace').stdout


for line in vulkaninfo('--summary').splitlines():
    if re.search(r'deviceName|apiVersion|driverInfo', line):
        print(line.strip())

rows, names, section, feats = [], [], None, set()
for line in vulkaninfo('--show-formats').splitlines():
    if line.startswith('Common Format Group'):
        names, section = [], None
    elif line.startswith('\tFORMAT_'):
        names.append(line.strip()[len('FORMAT_'):])
    elif line.startswith('\toptimalTilingFeatures'):
        section, feats = 'optimal', set()
    elif line.startswith('\tbufferFeatures'):
        if section == 'optimal':   # the group's optimal-tiling features are complete: one row per wanted format
            yn = lambda bit: 'yes' if bit in feats else 'no'
            for n in names:
                if n in WANTED:
                    rows.append(f'{n:<16} storage image: {yn("STORAGE_IMAGE"):<3}  blit source: {yn("BLIT_SRC"):<3}  '
                                f'blit destination: {yn("BLIT_DST")}')
        section = None
    elif section == 'optimal':
        m = re.match(r'\t\tFORMAT_FEATURE_2_(\w+)_BIT$', line)
        if m: feats.add(m.group(1))

if len(rows) != len(WANTED):
    sys.exit(f'found {len(rows)} of the {len(WANTED)} formats: vulkaninfo\'s layout has changed')
print('\n'.join(sorted(rows)))
