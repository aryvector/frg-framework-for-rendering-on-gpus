"""Lesson 123's specification quotes: each sentence the page quotes that is not a VUID's own text, from Vulkan-Docs at
the tag v1.4.357, with its file and line numbers (the VUID texts are in words.out).
    python spec.py > spec.out      (needs the internet: it reads the files from github.com)
Each quote is found by its first words, with its last words at most 6 lines below; the lines between are printed as
they stand in the source (pname:, flink: and must: are the specification's markup)."""
import sys, urllib.request

TAG = 'v1.4.357'
QUOTES = [   # (file, the sentence's first words, its last words)
    ('chapters/raytracing.adoc', 'Each entry in the shader binding table consists of', 'shaders, or all zeros to refer'),
    ('chapters/raytracing.adoc', 'The application must: organize the contents', 'records.'),
    ('chapters/raytracing.adoc', 'For flink:vkCmdTraceRaysKHR, the location of the ray generation', '-- there is no indexing.'),
    ('chapters/raytracing.adoc', 'All data accessed must: be less than pname:pHitShaderBindingTable->size',
     'bytes from the base address.'),
    ('chapters/resources.adoc', 'pname:deviceAddress is the device address', 'zero if the region is unused.'),
]
sys.stdout.reconfigure(newline='\n')
files = {}
for name, first, last in QUOTES:
    if name not in files:
        url = f'https://raw.githubusercontent.com/KhronosGroup/Vulkan-Docs/{TAG}/{name}'
        files[name] = urllib.request.urlopen(url, timeout=60).read().decode('utf-8').splitlines()
    lines = files[name]
    found = []
    for s, line in enumerate(lines):
        if first in line:
            ends = [e for e in range(s, min(s + 7, len(lines))) if last in lines[e]]
            if ends:
                found.append((s, ends[0]))
    assert len(found) == 1, (name, first, len(found))
    s, e = found[0]
    print(f'Vulkan-Docs {TAG}, {name}:{s + 1}-{e + 1}')
    for k in range(s, e + 1):
        print('    ' + lines[k])
