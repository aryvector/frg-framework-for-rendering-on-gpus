"""Lesson 49: FormatTable.hpp beside the Vulkan registry it was made from (1.3.275) and the one installed with the SDK
here (1.4.357): how many formats each has, which the table leaves out, and what each calls R16G16_S10_5_NV.
    python registry.py <your course folder> > registry.out
Reads %VULKAN_SDK%/share/vulkan/registry/vk.xml (Vulkan SDK 1.4.357, Windows 11) and downloads the 1.3.275 vk.xml
from the Vulkan-Headers repository (tag v1.3.275), so it needs the network. Not shipped (renders/.noship)."""
import os, re, sys, tempfile, urllib.request
import xml.etree.ElementTree as ET

C = sys.argv[1]
table = open(os.path.join(C, 'frg', 'include', 'Formats', 'FormatTable.hpp'), encoding='utf-8').read()
names = re.findall(r'^\s*\{(VK_FORMAT_\w+), "', table, re.M)


def formats(path):
    """name -> (numericFormat of each component, YCbCr with chroma subsampling or planes)"""
    out = {}
    for f in ET.parse(path).getroot().iter('format'):
        comps = [c.get('numericFormat') for c in f.iter('component')]
        out[f.get('name')] = (comps, f.get('chroma') is not None or any(True for _ in f.iter('plane')))
    return out


def aliases(path):
    """an old name -> the name it now stands for (the registry's enum aliases of VkFormat)"""
    root = ET.parse(path).getroot()
    out = {}
    for e in root.iter('enum'):
        if e.get('alias') and e.get('name', '').startswith('VK_FORMAT_') and e.get('alias').startswith('VK_FORMAT_'):
            out[e.get('name')] = e.get('alias')
    return out


tmp = os.path.join(tempfile.mkdtemp(prefix='vkxml-'), 'vk-1.3.275.xml')
urllib.request.urlretrieve('https://raw.githubusercontent.com/KhronosGroup/Vulkan-Headers/v1.3.275/registry/vk.xml', tmp)
old = formats(tmp)
sdk = os.path.join(os.environ['VULKAN_SDK'], 'share', 'vulkan', 'registry', 'vk.xml')
new, renamed = formats(sdk), aliases(sdk)
plain_old = {n for n, (_, ycbcr) in old.items() if not ycbcr}
plain_new = {n for n, (_, ycbcr) in new.items() if not ycbcr}

print(f'FormatTable.hpp: {len(names)} formats')
print(f'1.3.275 registry: {len(old)} formats, {len(old) - len(plain_old)} of them YCbCr with chroma subsampling or planes,'
      f' {len(plain_old)} without')
print(f'  the table is exactly those {len(plain_old)}: {"yes" if set(names) == plain_old else "no"}')
print(f'1.4.357 registry (the SDK installed here): {len(new)} formats, {len(new) - len(plain_new)} of them YCbCr with chroma'
      f' subsampling or planes, {len(plain_new)} without')
kept = [n for n in names if n in plain_new]
moved = [n for n in names if n not in plain_new]
print(f'  of the table\'s {len(names)}: {len(kept)} under the same name, {len(moved)} under new names:')
for n in moved: print(f'    {n} is now {renamed.get(n, "(not found)")}')
added = sorted(plain_new - set(names) - {renamed.get(n) for n in moved})
print(f'  without chroma subsampling or planes and not in the table: {len(added)}')
for n in ('VK_FORMAT_R16G16_S10_5_NV', 'VK_FORMAT_R16G16_SFIXED5_NV'):
    if n in old: print(f'1.3.275: {n}, components {", ".join(old[n][0])}')
    if n in new: print(f'1.4.357: {n}, components {", ".join(new[n][0])}')
