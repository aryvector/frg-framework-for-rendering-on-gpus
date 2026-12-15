"""Each quotation of the specification on Lesson 82's page, found in Vulkan-Docs tag v1.4.357.
    python specquotes.py > specquotes.out      (fetches three chapters of KhronosGroup/Vulkan-Docs from GitHub)
asciidoc markup (`must:`, `pname:`, `ename:`, line breaks) is read as plain words; each quote prints its file and line."""
import re
import urllib.request

TAG = 'v1.4.357'
FILES = ['drawing.adoc', 'features.adoc', 'interfaces.adoc']
QUOTES = [
    'The members of VkDrawIndirectCommand have the same meaning as the similarly named parameters of vkCmdDraw',
    'the drawCount parameter to the vkCmdDrawIndirect and vkCmdDrawIndexedIndirect commands must be 0 or 1',
    'The maxDrawIndirectCount member of the VkPhysicalDeviceLimits structure must also be 1 if this feature is not supported',
    'the firstInstance member of all VkDrawIndirectCommand and VkDrawIndexedIndirectCommand structures that are provided to the vkCmdDrawIndirect and vkCmdDrawIndexedIndirect commands must be 0',
    'InstanceIndex begins at the firstInstance parameter to vkCmdDraw or vkCmdDrawIndexed or at the firstInstance member of a structure consumed by vkCmdDrawIndirect or vkCmdDrawIndexedIndirect',
]


def words(line):
    line = re.sub(r'<<[^,>]*,([^>]*)>>', r'\1', line)          # a link <<anchor,its words>>
    line = re.sub(r'\b(must|may|can|should|cannot|required|optional):', r'\1', line)
    line = re.sub(r'\b(?:pname|code|sname|ename|fname|slink|elink|flink|dlink|tlink):', '', line)
    return line.split()


bad = 0
print(f'Vulkan-Docs {TAG}, chapters {", ".join(FILES)}')
for name in FILES:
    url = f'https://raw.githubusercontent.com/KhronosGroup/Vulkan-Docs/{TAG}/chapters/{name}'
    lines = urllib.request.urlopen(url).read().decode('utf-8').splitlines()
    flat, at = [], []                      # every word of the chapter, and the line it is on
    for n, line in enumerate(lines, 1):
        for w in words(line):
            flat.append(w); at.append(n)
    text = ' '.join(flat)
    starts = [0]                           # character offset of each word in text
    for w in flat[:-1]:
        starts.append(starts[-1] + len(w) + 1)
    for q in list(QUOTES):
        k = text.find(q)
        if k >= 0:
            i = max(j for j, s in enumerate(starts) if s <= k)
            print(f'found  {name}:{at[i]}  "{q}"')
            QUOTES.remove(q)
for q in QUOTES:
    bad += 1
    print(f'NOT FOUND  "{q}"')
print(f'{bad} not found')
