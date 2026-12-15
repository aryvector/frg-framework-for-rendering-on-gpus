"""Lesson 85, Step 4: the rules the page quotes, as the Vulkan SDK's own registry files give them.
    python specquotes.py > specquotes.out
Run on Windows 11 with the Vulkan SDK 1.4.357. It reads two files the SDK installs, %VULKAN_SDK%\\share\\vulkan\\registry\\
validusage.json (the text of every VUID) and vk.xml (the registry: here, the stages ALL_TRANSFER stands for). The
specification's prose (the chapter on features, the page for vkCmdFillBuffer, the stage descriptions) is in neither."""
import html, json, os, re

REGISTRY = os.path.join(os.environ['VULKAN_SDK'], 'share', 'vulkan', 'registry')
VUIDS = ['VUID-vkCmdDrawIndirect-drawCount-02718', 'VUID-vkCmdDrawIndexedIndirect-drawCount-02718',
         'VUID-vkCmdDrawIndirectCount-countBuffer-02717', 'VUID-vkCmdDrawIndexedIndirectCount-countBuffer-02717']

with open(os.path.join(REGISTRY, 'validusage.json'), encoding='utf-8') as f:
    usage = json.load(f)
print('validusage.json, version', usage['version info']['api version'])
found = {}
def walk(node):
    if isinstance(node, dict):
        if node.get('vuid') in VUIDS:
            found.setdefault(node['vuid'], html.unescape(re.sub(r'<[^>]+>', '', node['text'])))
        for value in node.values():
            walk(value)
    elif isinstance(node, list):
        for value in node:
            walk(value)
walk(usage)
for vuid in VUIDS:
    print(f'  {vuid}: {found.get(vuid, "not in this registry")}')

with open(os.path.join(REGISTRY, 'vk.xml'), encoding='utf-8') as f:
    xml = f.read()
stage = re.search(r'<syncstage name="VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT".*?<syncequivalent stage="([^"]+)"', xml, re.S)
print('vk.xml: VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT stands for')
for name in stage.group(1).split(','):
    print('  ' + name)
