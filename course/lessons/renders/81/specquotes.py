"""Each quotation of the specification on Lesson 81's page, found in Vulkan-Docs tag v1.4.357.
    python specquotes.py > specquotes.out      (fetches three chapters of KhronosGroup/Vulkan-Docs from GitHub)
asciidoc markup (`must:`, `pname:`, `ename:`, line breaks) is read as plain words; each quote prints its file and line."""
import re
import urllib.request

TAG = 'v1.4.357'
FILES = ['queries.adoc', 'primsrast.adoc', 'fragops.adoc']
QUOTES = [
    'an implementation must return a result that matches the actual number of samples passed',
    'an implementation may generate any non-zero result value for the query if the count of passing samples is non-zero',
    'some implementations may only return zero or one',
    'the number of primitives processed by the Primitive Clipping stage',
    'the number of primitives output by the Primitive Clipping stage',
    'the counter is incremented by one or more',
    'by zero or more',
    'which lie outside the framebuffer are not produced, nor are they processed by any later stage of the pipeline',
    'Applications can double-buffer query pool usage, with a pool per frame',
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
