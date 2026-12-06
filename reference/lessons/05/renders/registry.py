#!/usr/bin/env python3
"""Lesson 05, Step 20's Deeper: the registry's count of types marked allowduplicate, and the texts of the two VUIDs, in
the Vulkan SDK 1.4.357 installed here (Windows 11). Writes registry.out beside this script.
    python3 registry.py            (VULKAN_SDK set, as the SDK's installer sets it)"""
import json, os, re
from pathlib import Path

R = Path(os.environ['VULKAN_SDK']) / 'share' / 'vulkan' / 'registry'
xml = (R / 'vk.xml').read_text(encoding='utf-8')
version = re.search(r'VK_HEADER_VERSION</name> ([0-9]+)', xml).group(1)
duplicates = xml.count('allowduplicate="true"')
out = [f'== {R} (VK_HEADER_VERSION {version})', f'  types marked allowduplicate="true" in vk.xml: {duplicates}']
v = json.loads((R / 'validusage.json').read_text(encoding='utf-8'))['validation']['VkInstanceCreateInfo']
for block in v.values():
    for e in block:
        if e['vuid'] in ('VUID-VkInstanceCreateInfo-sType-unique', 'VUID-VkInstanceCreateInfo-pNext-pNext'):
            text = re.sub(r'<[^>]+>', '', e['text'])
            out.append(f"  {e['vuid']}: {text}")
            if e['vuid'].endswith('pNext-pNext'):
                out.append(f"    structure types it lists: {len(re.findall(r'Vk[A-Za-z0-9]+', text.split('NULL or a pointer')[-1]))}")
(Path(__file__).resolve().parent / 'registry.out').write_text('\n'.join(out) + '\n', encoding='utf-8')
print('\n'.join(out))
