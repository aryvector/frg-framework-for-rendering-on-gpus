"""Lesson 71, App A with variants/a27-tiles-sized-array.patch (its tiles declared float sum[256], the type of its shared
float part[256]): what the validation layer says when the meter's shader module is made. appvariants.py shows where
RunApps stops; this prints the layer's words, and which shader compiler the app was built with.
    python sized_array.py <your course folder> > sized_array.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357, shaderc and tools) and Mesa's lavapipe, the only Vulkan device. It reads the maintainer's files (the answers,
frgtools), not in your copy, so it does not ship (renders/.noship)."""
import os, subprocess, sys, textwrap
from app71 import C, HERE, SDK, LOCK, STAMP, build, layer_errors
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

d = build('a', f'{SCRATCH_DIR}/sized71', f'{HERE}/variants/a27-tiles-sized-array.patch')
with Lock(LOCK):
    code, text = refapp(d, [], C)
print(f'exit code of the run as RunApps makes it: {code}')
v = subprocess.run([f'{SDK}/Bin/glslc.exe', '--version'], capture_output=True, text=True).stdout.splitlines()[0]
print(f'the shader compiler the app was built with (the SDK\'s shaderc, shaderc_shared.dll): {v}')
with open(f'{d}/Build/run.log', encoding='utf-8', errors='replace') as f:
    lines = [STAMP.sub('', l.rstrip('\n')) for l in f]
for e in layer_errors(lines):
    for l in e:
        for w in textwrap.wrap(l, 110, break_on_hyphens=False, replace_whitespace=False) or ['']:
            print(w)
